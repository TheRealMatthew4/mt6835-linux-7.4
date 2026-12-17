/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (C) 2014-2019 MediaTek Inc.
 *
 * Author: Tianping.Fang <tianping.fang@mediatek.com>
 *        Sean Wang <sean.wang@mediatek.com>
 */

#ifndef _LINUX_MFD_MT6397_RTC_H_
#define _LINUX_MFD_MT6397_RTC_H_

#include <linux/jiffies.h>
#include <linux/mutex.h>
#include <linux/regmap.h>
#include <linux/rtc.h>

#define RTC_BBPU               0x0000
#define RTC_BBPU_CBUSY         BIT(6)
#define RTC_BBPU_KEY            (0x43 << 8)

#define RTC_WRTGR_MT6358       0x003a
#define RTC_WRTGR_MT6397       0x003c
#define RTC_WRTGR_MT6323       RTC_WRTGR_MT6397

#define RTC_IRQ_STA            0x0002
#define RTC_IRQ_STA_AL         BIT(0)
#define RTC_IRQ_STA_LP         BIT(3)

#define RTC_IRQ_EN             0x0004
#define RTC_IRQ_EN_AL          BIT(0)
#define RTC_IRQ_EN_ONESHOT     BIT(2)
#define RTC_IRQ_EN_LP          BIT(3)
#define RTC_IRQ_EN_ONESHOT_AL  (RTC_IRQ_EN_ONESHOT | RTC_IRQ_EN_AL)

#define RTC_AL_MASK            0x0008
#define RTC_AL_MASK_DOW                BIT(4)

#define RTC_TC_SEC             0x000a
#define RTC_TC_MTH_MASK        0x000f
/* Min, Hour, Dom... register offset to RTC_TC_SEC */
#define RTC_OFFSET_SEC         0
#define RTC_OFFSET_MIN         1
#define RTC_OFFSET_HOUR                2
#define RTC_OFFSET_DOM         3
#define RTC_OFFSET_DOW         4
#define RTC_OFFSET_MTH         5
#define RTC_OFFSET_YEAR                6
#define RTC_OFFSET_COUNT       7

#define RTC_AL_SEC             0x0018

/* The high byte of four of the alarms is spare, always-on storage */
#define RTC_AL_HOU             0x001c
#define RTC_AL_DOM             0x001e
#define RTC_AL_DOW             0x0020
#define RTC_AL_MTH             0x0022
#define RTC_SPARE_MASK         GENMASK(15, 8)

#define RTC_AL_SEC_MASK        0x003f
#define RTC_AL_MIN_MASK        0x003f
#define RTC_AL_HOU_MASK        0x001f
#define RTC_AL_DOM_MASK        0x001f
#define RTC_AL_DOW_MASK        0x0007
#define RTC_AL_MTH_MASK        0x000f
#define RTC_AL_YEA_MASK        0x007f

#define RTC_PDN2               0x002e
#define RTC_PDN2_PWRON_ALARM   BIT(4)

#define MTK_RTC_POLL_DELAY_US  10
#define MTK_RTC_POLL_TIMEOUT   (jiffies_to_usecs(HZ))

/**
 * struct mtk_rtc_data - per-PMIC RTC description
 * @wrtgr:     offset of the write trigger register
 * @base:      register base of the RTC, for PMICs whose MFD core does not
 *             provide it as a memory resource
 * @spmi:      the PMIC is on SPMI, with 8-bit registers: the RTC's 16-bit
 *             registers are accessed as low/high byte pairs
 * @no_spare:  the high bytes of the alarm registers are not free for use as
 *             spare storage, so no nvmem device is registered for them
 * @year_1968: the year register counts from 1968, as the bootloader of
 *             this PMIC's platforms keeps it (rather than from 1900)
 * @ckpdn:     PMIC clock gate register (1 = gated), for PMICs whose RTC
 *             clocks may be gated: writes only reach the RTC with them running
 * @ckpdn_set: PMIC register that gates clocks (write 1 to gate)
 * @ckpdn_clr: PMIC register that ungates clocks (write 1 to ungate)
 * @ckpdn_32k: the RTC 32 kHz clock bit in @ckpdn_set/@ckpdn_clr
 * @ckpdn_mclk: the RTC main clock bit in @ckpdn_set/@ckpdn_clr
 */
struct mtk_rtc_data {
	u32                     wrtgr;
	u32                     base;
	bool                    spmi;
	bool                    no_spare;
	bool                    year_1968;
	u32                     ckpdn;
	u32                     ckpdn_set;
	u32                     ckpdn_clr;
	u8                      ckpdn_32k;
	u8                      ckpdn_mclk;
};

struct mt6397_rtc {
	struct rtc_device       *rtc_dev;

	/* Protect register access from multiple tasks */
	struct mutex            lock;
	struct regmap           *regmap;
	/* The PMIC's own regmap, for the clock gates (with @ckpdn) */
	struct regmap           *pmic_regmap;
	/* RTC clock bits that were gated before the current write */
	unsigned int            ckpdn_gated;
	int                     irq;
	u32                     addr_base;
	const struct mtk_rtc_data *data;
};

#endif /* _LINUX_MFD_MT6397_RTC_H_ */
