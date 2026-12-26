/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright (c) 2026 TheRealMatthew4 */
/* linux/of_gpio.h left the kernel in 7.4. This board has none of the GPIO
 * properties the CCCI code asks for, so answer "not found". */
#ifndef VEGAS_OF_GPIO_STUB
#define VEGAS_OF_GPIO_STUB
#include <linux/of.h>
#include <linux/gpio.h>
static inline int of_get_named_gpio(const struct device_node *np, const char *name, int index)
{ return -ENOENT; }
#endif
