// SPDX-License-Identifier: GPL-2.0
/*
 * DRM driver for the TXD FT8725 DSI panel (1080x2388, DSC, 120 Hz) of the
 * Motorola Moto G Power 2026 ("vegas").
 *
 * The panel's start-up commands, video timing and compression settings are not
 * in this file: vegas/extract-panel.py reads them from the stock panel module of
 * your own phone into panel-focaltech-ft8725-stock.h. The structure follows
 * panel-himax-hx83102.c, including its handoff of the DSC configuration to the
 * DSI host through dsi->dsc.
 *
 * Copyright (c) 2026 TheRealMatthew4
 */

#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/regulator/consumer.h>

#include <drm/display/drm_dsc.h>
#include <drm/display/drm_dsc_helper.h>
#include <drm/drm_connector.h>
#include <drm/drm_mipi_dsi.h>
#include <drm/drm_modes.h>
#include <drm/drm_panel.h>

#if !__has_include("panel-focaltech-ft8725-stock.h")
#error "Missing panel data: run vegas/extract-panel.py on your phone's stock panel module (see vegas/README.md)"
#endif
#include "panel-focaltech-ft8725-stock.h"

struct ft8725 {
	struct drm_panel panel;
	struct mipi_dsi_device *dsi;
	struct regulator *vio;
	struct regulator *avdd;
	struct regulator *avee;
	struct gpio_desc *reset;
	struct drm_dsc_config dsc;
};

static inline struct ft8725 *to_ft8725(struct drm_panel *panel)
{
	return container_of(panel, struct ft8725, panel);
}

/*
 * The panel runs at 120 Hz. The slower rates keep the pixel clock and wait longer
 * before each frame: "extra" is the number of blank lines added for that.
 * 120 Hz comes first, it is the preferred mode.
 */
#define FT8725_MODE(extra, flags) {			\
	.clock = FT8725_STOCK_CLOCK,			\
	.hdisplay = 1080,				\
	.hsync_start = FT8725_STOCK_HSS,		\
	.hsync_end = FT8725_STOCK_HSE,			\
	.htotal = FT8725_STOCK_HT,			\
	.vdisplay = 2388,				\
	.vsync_start = FT8725_STOCK_VSS + (extra),	\
	.vsync_end = FT8725_STOCK_VSE + (extra),	\
	.vtotal = FT8725_STOCK_VT + (extra),		\
	.type = DRM_MODE_TYPE_DRIVER | (flags),		\
}

static const struct drm_display_mode ft8725_modes[] = {
	FT8725_MODE(0, DRM_MODE_TYPE_PREFERRED),	/* 120 Hz */
	FT8725_MODE(FT8725_STOCK_VT / 3, 0),		/* 90 Hz */
	FT8725_MODE(FT8725_STOCK_VT, 0),		/* 60 Hz */
};

static int ft8725_init_sequence(struct ft8725 *ctx)
{
	struct mipi_dsi_multi_context dsi_ctx = { .dsi = ctx->dsi };
	int i;

	for (i = 0; i < ARRAY_SIZE(ft8725_stock_init); i++) {
		if (ft8725_stock_init[i].generic)
			mipi_dsi_generic_write_multi(&dsi_ctx, ft8725_stock_init[i].data,
						     ft8725_stock_init[i].len);
		else
			mipi_dsi_dcs_write_buffer_multi(&dsi_ctx, ft8725_stock_init[i].data,
							ft8725_stock_init[i].len);
		if (ft8725_stock_init[i].delay_ms)
			mipi_dsi_msleep(&dsi_ctx, ft8725_stock_init[i].delay_ms);
	}

	return dsi_ctx.accum_err;
}

static int ft8725_prepare(struct drm_panel *panel)
{
	struct ft8725 *ctx = to_ft8725(panel);
	int ret;

	gpiod_set_value_cansleep(ctx->reset, 1);	/* reset asserted */
	usleep_range(5000, 6000);

	ret = regulator_enable(ctx->vio);
	if (ret)
		return ret;
	ret = regulator_enable(ctx->avdd);
	if (ret)
		goto off_vio;
	ret = regulator_enable(ctx->avee);
	if (ret)
		goto off_avdd;

	usleep_range(1000, 2000);
	gpiod_set_value_cansleep(ctx->reset, 0);
	usleep_range(1000, 2000);
	gpiod_set_value_cansleep(ctx->reset, 1);
	usleep_range(1000, 2000);
	gpiod_set_value_cansleep(ctx->reset, 0);
	msleep(11);

	ret = ft8725_init_sequence(ctx);
	if (ret)
		goto off_reset;

	return 0;

off_reset:
	gpiod_set_value_cansleep(ctx->reset, 1);
	regulator_disable(ctx->avee);
off_avdd:
	regulator_disable(ctx->avdd);
off_vio:
	regulator_disable(ctx->vio);
	return ret;
}

static int ft8725_enable(struct drm_panel *panel)
{
	struct ft8725 *ctx = to_ft8725(panel);
	u8 pm = 0xff, pf = 0xff, sm = 0xff;
	int r1, r2, r3;

	/* Bring-up diagnostics: what does the panel say once video runs? */
	r1 = mipi_dsi_dcs_get_power_mode(ctx->dsi, &pm);
	r2 = mipi_dsi_dcs_get_pixel_format(ctx->dsi, &pf);
	r3 = mipi_dsi_dcs_read(ctx->dsi, 0x0d, &sm, 1);
	dev_info(&ctx->dsi->dev, "panel state: power mode %#x (%d), pixel format %#x (%d), display mode %#x (%d)\n",
		 pm, r1, pf, r2, sm, r3);

	return 0;
}

static int ft8725_disable(struct drm_panel *panel)
{
	struct ft8725 *ctx = to_ft8725(panel);
	struct mipi_dsi_multi_context dsi_ctx = { .dsi = ctx->dsi };

	mipi_dsi_dcs_set_display_off_multi(&dsi_ctx);
	mipi_dsi_msleep(&dsi_ctx, 20);
	mipi_dsi_dcs_enter_sleep_mode_multi(&dsi_ctx);
	mipi_dsi_msleep(&dsi_ctx, 100);

	return dsi_ctx.accum_err;
}

static int ft8725_unprepare(struct drm_panel *panel)
{
	struct ft8725 *ctx = to_ft8725(panel);

	gpiod_set_value_cansleep(ctx->reset, 1);
	usleep_range(1000, 2000);
	regulator_disable(ctx->avee);
	regulator_disable(ctx->avdd);
	usleep_range(5000, 7000);
	regulator_disable(ctx->vio);

	return 0;
}

static int ft8725_get_modes(struct drm_panel *panel,
			    struct drm_connector *connector)
{
	struct drm_display_mode *mode;
	int i;

	for (i = 0; i < ARRAY_SIZE(ft8725_modes); i++) {
		mode = drm_mode_duplicate(connector->dev, &ft8725_modes[i]);
		if (!mode)
			return i ? i : -ENOMEM;

		drm_mode_set_name(mode);
		drm_mode_probed_add(connector, mode);
	}

	/* Approximate size of the 6.8" panel; the vendor tree does not state it. */
	connector->display_info.width_mm = 71;
	connector->display_info.height_mm = 157;
	connector->display_info.bpc = 8;

	return ARRAY_SIZE(ft8725_modes);
}

static const struct drm_panel_funcs ft8725_funcs = {
	.prepare = ft8725_prepare,
	.unprepare = ft8725_unprepare,
	.enable = ft8725_enable,
	.disable = ft8725_disable,
	.get_modes = ft8725_get_modes,
};

static int ft8725_dsc_init(struct drm_dsc_config *dsc)
{
	int ret;

	/* DSC 1.1, 8 bpp, two 540x12 slices: from the vendor's ext_params. */
	dsc->dsc_version_major = 1;
	dsc->dsc_version_minor = 1;
	dsc->bits_per_component = 8;
	dsc->bits_per_pixel = 8 << 4;
	dsc->convert_rgb = true;
	dsc->block_pred_enable = true;
	dsc->line_buf_depth = 9;
	dsc->pic_width = 1080;
	dsc->pic_height = 2388;
	dsc->slice_width = FT8725_STOCK_SLICE_WIDTH;
	dsc->slice_height = FT8725_STOCK_SLICE_HEIGHT;
	dsc->slice_count = 1080 / FT8725_STOCK_SLICE_WIDTH;
	dsc->slice_chunk_size = FT8725_STOCK_SLICE_WIDTH;

	drm_dsc_set_const_params(dsc);
	drm_dsc_set_rc_buf_thresh(dsc);
	ret = drm_dsc_setup_rc_params(dsc, DRM_DSC_1_1_PRE_SCR);
	if (ret)
		return ret;
	dsc->initial_scale_value = drm_dsc_initial_scale_value(dsc);
	ret = drm_dsc_compute_rc_parameters(dsc);
	if (ret)
		return ret;

	/*
	 * The bootloader's working DSC registers hold a decoder delay of 616
	 * (the vendor's value), where the generic computation gives 526. All
	 * other rate-control words of the two sets are identical.
	 */
	dsc->initial_dec_delay = FT8725_STOCK_DEC_DELAY;

	return 0;
}

static int ft8725_probe(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	struct ft8725 *ctx;
	int ret;

	ctx = devm_drm_panel_alloc(dev, struct ft8725, panel, &ft8725_funcs,
				   DRM_MODE_CONNECTOR_DSI);
	if (IS_ERR(ctx))
		return PTR_ERR(ctx);

	ctx->dsi = dsi;

	ctx->vio = devm_regulator_get(dev, "vio");
	if (IS_ERR(ctx->vio))
		return PTR_ERR(ctx->vio);
	ctx->avdd = devm_regulator_get(dev, "avdd");
	if (IS_ERR(ctx->avdd))
		return PTR_ERR(ctx->avdd);
	ctx->avee = devm_regulator_get(dev, "avee");
	if (IS_ERR(ctx->avee))
		return PTR_ERR(ctx->avee);

	ctx->reset = devm_gpiod_get(dev, "reset", GPIOD_OUT_HIGH);
	if (IS_ERR(ctx->reset))
		return dev_err_probe(dev, PTR_ERR(ctx->reset), "no reset GPIO\n");

	ctx->panel.prepare_prev_first = true;

	ret = drm_panel_of_backlight(&ctx->panel);
	if (ret)
		return ret;

	ret = ft8725_dsc_init(&ctx->dsc);
	if (ret)
		return dev_err_probe(dev, ret, "invalid DSC configuration\n");

	dsi->lanes = 4;
	dsi->format = MIPI_DSI_FMT_RGB888;
	/*
	 * The vendor driver's flags say burst (0xc03), but the bootloader's
	 * working DSI registers are in sync-pulse mode (MODE_CTRL 1, porch
	 * word counts of the DSC sync-pulse form), so use that.
	 */
	dsi->mode_flags = MIPI_DSI_MODE_VIDEO | MIPI_DSI_MODE_VIDEO_SYNC_PULSE |
			  MIPI_DSI_CLOCK_NON_CONTINUOUS | MIPI_DSI_MODE_LPM;
	dsi->dsc = &ctx->dsc;
	/* 1034 Mbit/s per lane, from the vendor's ext_params */
	dsi->hs_rate = 1034000000;

	mipi_dsi_set_drvdata(dsi, ctx);

	ret = devm_drm_panel_add(dev, &ctx->panel);
	if (ret)
		return ret;

	return devm_mipi_dsi_attach(dev, dsi);
}

static const struct of_device_id ft8725_of_match[] = {
	{ .compatible = "txd,ft8725-vdo-fhd-120hz" },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, ft8725_of_match);

static struct mipi_dsi_driver ft8725_driver = {
	.probe = ft8725_probe,
	.driver = {
		.name = "panel-focaltech-ft8725",
		.of_match_table = ft8725_of_match,
	},
};
module_mipi_dsi_driver(ft8725_driver);

MODULE_DESCRIPTION("DRM driver for the TXD FT8725 DSI panel of the Moto G Power 2026");
MODULE_LICENSE("GPL");
