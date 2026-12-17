// SPDX-License-Identifier: GPL-2.0
/*
 * Keeps the framebuffer that MediaTek's LK bootloader leaves on screen out
 * of the kernel's linear map, so simple-framebuffer can map it.
 *
 * LK reserves its framebuffer as an ordinary (mapped) reserved-memory region.
 * On arm64, ioremap() refuses memory in the linear map, so simplefb cannot
 * use it. Describing the range again as a no-map reserved-memory node in the
 * kernel DTB is not possible either: LK rejects any reserved-memory node that
 * overlaps one of its own regions and halts.
 *
 * With "mtk_lk_fb_nomap" on the command line, this marks the framebuffer
 * range as no-map before the linear map is built. The range is taken from
 * LK's /chosen properties atag,videolfb-fb_base_h, atag,videolfb-fb_base_l
 * and atag,videolfb-vramSize.
 */

#define pr_fmt(fmt) "mtk-lk-fb: " fmt

#include <linux/init.h>
#include <linux/memblock.h>
#include <linux/of_fdt.h>
#include <linux/printk.h>

static bool __init chosen_u32(int node, const char *name, u32 *val)
{
	const __be32 *prop;
	int len;

	prop = of_get_flat_dt_prop(node, name, &len);
	if (!prop || len < sizeof(*prop))
		return false;
	*val = be32_to_cpup(prop);
	return true;
}

static int __init mtk_lk_fb_nomap(char *unused)
{
	u32 base_h, base_l, size;
	phys_addr_t base;
	int chosen, ret;

	chosen = of_get_flat_dt_subnode_by_name(of_get_flat_dt_root(), "chosen");
	if (chosen < 0 ||
	    !chosen_u32(chosen, "atag,videolfb-fb_base_h", &base_h) ||
	    !chosen_u32(chosen, "atag,videolfb-fb_base_l", &base_l) ||
	    !chosen_u32(chosen, "atag,videolfb-vramSize", &size) || !size) {
		pr_warn("no LK framebuffer described in /chosen\n");
		return 0;
	}

	base = ((phys_addr_t)base_h << 32) | base_l;
	ret = memblock_mark_nomap(base, size);
	if (ret)
		pr_err("cannot mark %pa+%#x no-map: %d\n", &base, size, ret);
	else
		pr_info("%pa+%#x marked no-map\n", &base, size);

	return 0;
}
early_param("mtk_lk_fb_nomap", mtk_lk_fb_nomap);
