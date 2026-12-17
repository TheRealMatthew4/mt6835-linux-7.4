// SPDX-License-Identifier: GPL-2.0-only
/*
 * MediaTek MT6835 UFS configuration blocks: software resets of the UFS
 * host. Each block asserts a reset by writing its bit at 0x48 and
 * deasserts it by writing the same bit at 0x4c.
 *
 * Reset bits from MediaTek's MT6835 vendor device tree.
 */
#include <dt-bindings/reset/mediatek,mt6835-resets.h>

#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>

#include "reset.h"

static u16 ufscfg_rst_ofs[] = { 0x48 };

static u16 ufscfg_ao_rst_idx_map[] = {
	[MT6835_UFSAO_RST_UFS_UNIPRO] = 1,
};

static u16 ufscfg_pdn_rst_idx_map[] = {
	[MT6835_UFSPDN_RST_UFS_CRYPTO] = 2,
	[MT6835_UFSPDN_RST_UFSHCI] = 1,
};

static const struct mtk_clk_rst_desc ufscfg_ao_rst_desc = {
	.version = MTK_RST_SET_CLR,
	.rst_bank_ofs = ufscfg_rst_ofs,
	.rst_bank_nr = ARRAY_SIZE(ufscfg_rst_ofs),
	.rst_idx_map = ufscfg_ao_rst_idx_map,
	.rst_idx_map_nr = ARRAY_SIZE(ufscfg_ao_rst_idx_map),
};

static const struct mtk_clk_rst_desc ufscfg_pdn_rst_desc = {
	.version = MTK_RST_SET_CLR,
	.rst_bank_ofs = ufscfg_rst_ofs,
	.rst_bank_nr = ARRAY_SIZE(ufscfg_rst_ofs),
	.rst_idx_map = ufscfg_pdn_rst_idx_map,
	.rst_idx_map_nr = ARRAY_SIZE(ufscfg_pdn_rst_idx_map),
};

static int clk_mt6835_ufscfg_probe(struct platform_device *pdev)
{
	return mtk_register_reset_controller_with_dev(&pdev->dev,
						      of_device_get_match_data(&pdev->dev));
}

static const struct of_device_id of_match_clk_mt6835_ufscfg[] = {
	{ .compatible = "mediatek,mt6835-ufscfg-ao", .data = &ufscfg_ao_rst_desc },
	{ .compatible = "mediatek,mt6835-ufscfg-pdn", .data = &ufscfg_pdn_rst_desc },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, of_match_clk_mt6835_ufscfg);

static struct platform_driver clk_mt6835_ufscfg_drv = {
	.probe = clk_mt6835_ufscfg_probe,
	.driver = {
		.name = "clk-mt6835-ufscfg",
		.of_match_table = of_match_clk_mt6835_ufscfg,
	},
};
module_platform_driver(clk_mt6835_ufscfg_drv);

MODULE_DESCRIPTION("MediaTek MT6835 UFS configuration reset driver");
MODULE_LICENSE("GPL");
