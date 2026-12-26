/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2015 MediaTek Inc.
 */

#ifndef _MT_SYNC_WRITE_H
#define _MT_SYNC_WRITE_H

#if defined(__KERNEL__)

#include <linux/io.h>
#include <asm/cacheflush.h>

/*
 * Define macros.
 */
#define mt_reg_sync_writel(v, a) \
	__raw_writel((v), (void __force __iomem *)((a)))

#define mt_reg_sync_writew(v, a) \
	__raw_writew((v), (void __force __iomem *)((a)))

#define mt_reg_sync_writeb(v, a) \
	__raw_writeb((v), (void __force __iomem *)((a)))

#ifdef CONFIG_64BIT
#define mt_reg_sync_writeq(v, a) \
	__raw_writeq((v), (void __force __iomem *)((a)))
#endif

#else				/* __KERNEL__ */

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

#define mt_reg_sync_writel(v, a)        mt65xx_reg_sync_writel(v, a)
#define mt_reg_sync_writew(v, a)        mt65xx_reg_sync_writew(v, a)
#define mt_reg_sync_writeb(v, a)        mt65xx_reg_sync_writeb(v, a)

#define mt65xx_reg_sync_writel(v, a) \
	__raw_writel((v), (void __force __iomem *)((a)))

#define mt65xx_reg_sync_writew(v, a) \
	__raw_writew((v), (void __force __iomem *)((a)))

#define mt65xx_reg_sync_writeb(v, a) \
	__raw_writeb((v), (void __force __iomem *)((a)))

#endif				/* __KERNEL__ */

#endif				/* !_MT_SYNC_WRITE_H */
