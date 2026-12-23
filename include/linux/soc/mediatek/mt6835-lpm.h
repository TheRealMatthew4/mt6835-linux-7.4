/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __MT6835_LPM_H
#define __MT6835_LPM_H
#include <linux/types.h>

extern u32 mt6835_lpm_s2idle_state;
void mt6835_lpm_s2idle_enter(void);
void mt6835_lpm_s2idle_exit(void);

#endif
