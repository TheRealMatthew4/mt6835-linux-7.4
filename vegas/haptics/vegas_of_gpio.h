/* SPDX-License-Identifier: GPL-2.0 */
/* of_get_named_gpio() and linux/of_gpio.h are gone in 7.x. */
#include <linux/of.h>
#include <linux/gpio.h>
#include <linux/gpio/consumer.h>

static inline int vegas_named_gpio(struct device_node *np, const char *prop)
{
	struct gpio_desc *d;
	int number;

	/* "reset-gpio" -> con_id "reset" */
	d = fwnode_gpiod_get_index(of_fwnode_handle(np),
				   !strcmp(prop, "reset-gpio") ? "reset" : "irq",
				   0, GPIOD_ASIS, prop);
	if (IS_ERR(d))
		return PTR_ERR(d);
	number = desc_to_gpio(d);
	gpiod_put(d);
	return number;
}
#define of_get_named_gpio(np, prop, index) vegas_named_gpio(np, prop)

#define gpio_set_value_cansleep(n, v) gpiod_set_raw_value_cansleep(gpio_to_desc(n), v)
#define devm_gpio_free(dev, n) do { } while (0)	/* devm releases it */
