// SPDX-License-Identifier: GPL-2.0
/*
 * vegas-seninf: bring-up wrapper around MediaTek's open isp7_1 CSI PHY 2.0 code,
 * driven from debugfs on the Moto G Power 2026 (MT6835).
 *   echo "setup PORT LANES VC DT W H CAM PIXMODE BITS PIXRATE" > /sys/kernel/debug/vegas-seninf/cmd
 *   echo idle > .../cmd ; echo debug > .../cmd ; echo reset > .../cmd
 */
#include <linux/debugfs.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <linux/uaccess.h>

#include "mtk_cam-seninf.h"
#include "mtk_cam-seninf-hw.h"
#include "mtk_cam-seninf-route.h"

#define IF_BASE 0x1a004000
#define IF_LEN  0xa000
#define ANA_BASE 0x11c80000
#define ANA_LEN 0x10000

static struct seninf_ctx *ctx;
static struct mtk_cam_seninf_ops *ops = &mtk_csi_phy_2_0;
static struct platform_device *pdev;
static struct dentry *dir;
static void __iomem *if_base, *ana_base;

struct mtk_cam_seninf_ops *g_seninf_ops = &mtk_csi_phy_2_0;
EXPORT_SYMBOL_GPL(g_seninf_ops);

int update_isp_clk(struct seninf_ctx *c) { return 0; }

struct seninf_vc *mtk_cam_seninf_get_vc_by_pad(struct seninf_ctx *c, int idx)
{
	if (idx == PAD_SRC_RAW0 && c->vcinfo.cnt)
		return &c->vcinfo.vc[0];
	return NULL;
}

static int do_setup(int port, int lanes, int vc_id, int dt, int w, int h,
		    int cam, int pixmode, int bits, long long pixrate)
{
	struct seninf_vcinfo *vi = &ctx->vcinfo;
	struct seninf_vc *vc = &vi->vc[0];
	int ret, mux = SENINF_MUX1, intf;

	memset(vi, 0, sizeof(*vi));
	vi->cnt = 1;
	vc->vc = vc_id;
	vc->dt = dt;
	vc->out_pad = PAD_SRC_RAW0;
	vc->pixel_mode = pixmode;
	vc->group = 0;
	vc->enable = 1;
	vc->exp_hsize = w;
	vc->exp_vsize = h;
	vc->bit_depth = bits;
	vc->cam = cam;

	ctx->num_data_lanes = lanes;
	ctx->mipi_pixel_rate = pixrate;
	ctx->buffered_pixel_rate = pixrate;
	ctx->fps_n = 30;
	ctx->fps_d = 1;
	ctx->is_cphy = 0;
	ctx->dphy_settle_delay_dt = SENINF_DPHY_SETTLE_DELAY_DT;
	ctx->cphy_settle_delay_dt = SENINF_CPHY_SETTLE_DELAY_DT;
	ctx->settle_delay_ck = SENINF_SETTLE_DELAY_CK;
	ctx->hs_trail_parameter = SENINF_HS_TRAIL_PARAMETER;

	ret = ops->_init_port(ctx, port);
	if (ret)
		return ret;
	intf = ctx->seninfIdx;

	ops->_reset(ctx, intf);
	ops->_set_vc(ctx, intf, vi);
	ops->_set_csi_mipi(ctx);
	ops->_mux(ctx, mux);
	ops->_set_mux_ctrl(ctx, mux, 0, 0, MIPI_SENSOR + vc->group, vc->pixel_mode);
	ops->_set_top_mux_ctrl(ctx, mux, intf);
	vc->mux = mux;
	ops->_set_cammux_vc(ctx, cam, vc->vc, vc->dt, !!vc->dt, !!vc->dt);
	ops->_set_cammux_src(ctx, mux, cam, w, h, dt);
	ops->_set_cammux_chk_pixel_mode(ctx, cam, pixmode);
	ops->_cammux(ctx, cam);
	return 0;
}

static ssize_t cmd_write(struct file *f, const char __user *u, size_t n, loff_t *o)
{
	char b[160] = {};
	int port, lanes, vc, dt, w, h, cam, pm, bits;
	long long rate;
	int ret = 0;

	if (n >= sizeof(b) || copy_from_user(b, u, n))
		return -EINVAL;
	if (!strncmp(b, "setup", 5)) {
		if (sscanf(b + 5, "%d %d %d %i %d %d %d %d %d %lld", &port, &lanes, &vc, &dt,
			   &w, &h, &cam, &pm, &bits, &rate) != 10)
			return -EINVAL;
		ret = do_setup(port, lanes, vc, dt, w, h, cam, pm, bits, rate);
	} else if (!strncmp(b, "idle", 4)) {
		ret = ops->_set_idle(ctx);
	} else if (!strncmp(b, "debug", 5)) {
		ret = ops->_debug(ctx);
	} else if (!strncmp(b, "reset", 5)) {
		ret = ops->_reset(ctx, ctx->seninfIdx);
	} else {
		return -EINVAL;
	}
	return ret ? ret : n;
}
static const struct file_operations cmd_fops = { .write = cmd_write, .owner = THIS_MODULE };

static int __init vs_init(void)
{
	pdev = platform_device_register_simple("vegas-seninf", -1, NULL, 0);
	if (IS_ERR(pdev))
		return PTR_ERR(pdev);
	if_base = ioremap(IF_BASE, IF_LEN);
	ana_base = ioremap(ANA_BASE, ANA_LEN);
	ctx = kzalloc(sizeof(*ctx), GFP_KERNEL);
	if (!if_base || !ana_base || !ctx)
		return -ENOMEM;
	ctx->dev = &pdev->dev;
	mutex_init(&ctx->mutex);
	ops->seninf_num = 6;
	ops->mux_num = 9;
	ops->_init_iomem(ctx, if_base, ana_base);
	pr_info("vegas-seninf: if %px ana %px ctrl0 %px mux0 %px mux1 %px cammux %px top %px num %u/%u\n", if_base, ana_base, ctx->reg_if_ctrl[0], ctx->reg_if_mux[0], ctx->reg_if_mux[1], ctx->reg_if_cam_mux, ctx->reg_if_top, ops->seninf_num, ops->mux_num);
	dir = debugfs_create_dir("vegas-seninf", NULL);
	debugfs_create_file("cmd", 0200, dir, NULL, &cmd_fops);
	return 0;
}

static void __exit vs_exit(void)
{
	debugfs_remove_recursive(dir);
	iounmap(if_base);
	iounmap(ana_base);
	kfree(ctx);
	platform_device_unregister(pdev);
}
module_init(vs_init);
module_exit(vs_exit);
MODULE_DESCRIPTION("vegas seninf bring-up");
MODULE_LICENSE("GPL");
