// SPDX-License-Identifier: GPL-2.0
/*
 * Moto G Power 2026 (vegas, MT6835) camera power sequencer, bring-up helper.
 * Powers one sensor at a time (sysfs camN_power) following the stock imgsensor
 * power sequence tables, so the sensor can be probed over i2c-dev.
 */
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/iommu.h>
#include <linux/arm-smccc.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_platform.h>
#include <linux/pinctrl/consumer.h>
#include <linux/pm_runtime.h>
#include <linux/platform_device.h>
#include <linux/regulator/consumer.h>

#define NCAM 3
#define NSYS 24

static bool mclk_pin = true;
module_param(mclk_pin, bool, 0644);
static bool mclk_clk = true;
module_param(mclk_clk, bool, 0644);

static int tgmap[NCAM] = { 3, 0, 2 };
module_param_array(tgmap, int, NULL, 0644);
MODULE_PARM_DESC(tgmap, "camtg clock index per camera (CMMCLK pin n uses CAMTG n+1)");

struct vcam {
	struct pinctrl_state *mclk_on, *mclk_off;
	struct gpio_desc *rst, *avdd, *dvdd_gpio, *ois;
	struct regulator *dvdd, *af;
	bool on;
};

struct vcp {
	struct device *dev;
	struct pinctrl *pctl;
	struct clk *mclk24;
	struct clk *tg[4];
	struct clk *sys[NSYS];
	int nsys;
	bool sys_on;
	struct gpio_desc *iovdd;
	struct vcam cam[NCAM];
	struct mutex lock;
	int io_users;
};

#define CAM_BUF_BASE	0xc8000000UL
#define CAM_BUF_SIZE	0x04000000UL

/*
 * All multimedia masters share one IOMMU page table, so the reserved camera
 * buffer can be mapped 1:1 through the display's domain; the display's own
 * addresses are handed out from the top of the 4 GiB range, far above it.
 */
static int cam_map_buffer(struct device *dev)
{
	struct device_node *np;
	struct platform_device *ovl;
	struct iommu_domain *dom;
	int ret = -ENODEV;

	np = of_find_compatible_node(NULL, NULL, "mediatek,mt6835-disp-ovl");
	ovl = np ? of_find_device_by_node(np) : NULL;
	of_node_put(np);
	if (!ovl)
		return ret;
	dom = iommu_get_domain_for_dev(&ovl->dev);
	if (dom) {
		ret = 0;
		if (iommu_iova_to_phys(dom, CAM_BUF_BASE) != CAM_BUF_BASE)
			ret = iommu_map(dom, CAM_BUF_BASE, CAM_BUF_BASE, CAM_BUF_SIZE,
					IOMMU_READ | IOMMU_WRITE, GFP_KERNEL);
	}
	put_device(&ovl->dev);
	return ret;
}

static void io_get(struct vcp *p)
{
	if (p->io_users++ == 0)
		gpiod_set_value_cansleep(p->iovdd, 1);
}

static void io_put(struct vcp *p)
{
	if (--p->io_users == 0)
		gpiod_set_value_cansleep(p->iovdd, 0);
}

static int cam_on(struct vcp *p, int i)
{
	struct vcam *c = &p->cam[i];
	int ret;

	if (c->on)
		return 0;

	ret = clk_set_parent(p->tg[tgmap[i]], p->mclk24);
	if (ret)
		dev_warn(p->dev, "cam%d set_parent: %d\n", i, ret);

	gpiod_set_value_cansleep(c->rst, 0);
	usleep_range(1000, 1500);
	ret = mclk_clk ? clk_prepare_enable(p->tg[tgmap[i]]) : 0;
	if (ret)
		return ret;
	if (mclk_pin)
		pinctrl_select_state(p->pctl, c->mclk_on);
	usleep_range(1000, 1500);

	switch (i) {
	case 0:
		gpiod_set_value_cansleep(c->ois, 1);
		msleep(2);
		io_get(p);
		msleep(1);
		gpiod_set_value_cansleep(c->avdd, 1);
		msleep(1);
		regulator_set_voltage(c->dvdd, 1200000, 1200000);
		regulator_enable(c->dvdd);
		msleep(8);
		regulator_set_voltage(c->af, 2800000, 2800000);
		regulator_enable(c->af);
		msleep(1);
		break;
	case 1:
		io_get(p);
		msleep(1);
		regulator_set_voltage(c->dvdd, 1050000, 1050000);
		regulator_enable(c->dvdd);
		msleep(5);
		gpiod_set_value_cansleep(c->avdd, 1);
		msleep(4);
		break;
	case 2:
		io_get(p);
		msleep(4);
		gpiod_set_value_cansleep(c->avdd, 1);
		msleep(4);
		regulator_set_voltage(c->af, 2800000, 2800000);
		regulator_enable(c->af);
		msleep(1);
		gpiod_set_value_cansleep(c->dvdd_gpio, 1);
		msleep(9);
		break;
	}
	gpiod_set_value_cansleep(c->rst, 1);
	msleep(12);
	c->on = true;
	return 0;
}

static void cam_off(struct vcp *p, int i)
{
	struct vcam *c = &p->cam[i];

	if (!c->on)
		return;
	gpiod_set_value_cansleep(c->rst, 0);
	usleep_range(1000, 2000);
	switch (i) {
	case 0:
		regulator_disable(c->af);
		regulator_disable(c->dvdd);
		gpiod_set_value_cansleep(c->avdd, 0);
		io_put(p);
		gpiod_set_value_cansleep(c->ois, 0);
		break;
	case 1:
		gpiod_set_value_cansleep(c->avdd, 0);
		regulator_disable(c->dvdd);
		io_put(p);
		break;
	case 2:
		gpiod_set_value_cansleep(c->dvdd_gpio, 0);
		regulator_disable(c->af);
		gpiod_set_value_cansleep(c->avdd, 0);
		io_put(p);
		break;
	}
	pinctrl_select_state(p->pctl, c->mclk_off);
	if (mclk_clk)
		clk_disable_unprepare(p->tg[tgmap[i]]);
	c->on = false;
}

static ssize_t power_show(struct device *dev, struct device_attribute *a, char *buf)
{
	struct vcp *p = dev_get_drvdata(dev);
	int i = a->attr.name[3] - '0';

	return sysfs_emit(buf, "%d\n", p->cam[i].on);
}

static ssize_t power_store(struct device *dev, struct device_attribute *a,
			   const char *buf, size_t n)
{
	struct vcp *p = dev_get_drvdata(dev);
	int i = a->attr.name[3] - '0';
	bool v;
	int ret = 0;

	if (kstrtobool(buf, &v))
		return -EINVAL;
	mutex_lock(&p->lock);
	if (v)
		ret = cam_on(p, i);
	else
		cam_off(p, i);
	mutex_unlock(&p->lock);
	return ret ? ret : n;
}


/* manual control for experiments: "<cam> <rst|avdd|ois|dvddg|iovdd|mclk|dvdd|af> <val>" (dvdd/af in uV, 0 = off) */
static ssize_t raw_store(struct device *dev, struct device_attribute *a,
			 const char *buf, size_t n)
{
	struct vcp *p = dev_get_drvdata(dev);
	char what[16];
	int i, v, ret = 0;

	if (sscanf(buf, "%d %15s %d", &i, what, &v) != 3 || i < 0 || i >= NCAM)
		return -EINVAL;
	mutex_lock(&p->lock);
	if (!strcmp(what, "rst"))
		gpiod_set_value_cansleep(p->cam[i].rst, v);
	else if (!strcmp(what, "avdd"))
		gpiod_set_value_cansleep(p->cam[i].avdd, v);
	else if (!strcmp(what, "ois") && p->cam[i].ois)
		gpiod_set_value_cansleep(p->cam[i].ois, v);
	else if (!strcmp(what, "dvddg") && p->cam[i].dvdd_gpio)
		gpiod_set_value_cansleep(p->cam[i].dvdd_gpio, v);
	else if (!strcmp(what, "iovdd"))
		gpiod_set_value_cansleep(p->iovdd, v);
	else if (!strcmp(what, "mclk")) {
		if (v) {
			clk_set_parent(p->tg[tgmap[i]], p->mclk24);
			ret = clk_prepare_enable(p->tg[tgmap[i]]);
			pinctrl_select_state(p->pctl, p->cam[i].mclk_on);
		} else {
			pinctrl_select_state(p->pctl, p->cam[i].mclk_off);
			clk_disable_unprepare(p->tg[tgmap[i]]);
		}
	} else if ((!strcmp(what, "dvdd") && p->cam[i].dvdd) ||
		   (!strcmp(what, "af") && p->cam[i].af)) {
		struct regulator *r = what[0] == 'd' ? p->cam[i].dvdd : p->cam[i].af;

		if (v) {
			regulator_set_voltage(r, v, v);
			ret = regulator_enable(r);
		} else {
			regulator_disable(r);
		}
	} else {
		ret = -EINVAL;
	}
	mutex_unlock(&p->lock);
	return ret ? ret : n;
}
static DEVICE_ATTR_WO(raw);

static ssize_t camsys_on_show(struct device *dev, struct device_attribute *a, char *buf)
{
	struct vcp *p = dev_get_drvdata(dev);

	return sysfs_emit(buf, "%d\n", p->sys_on);
}

static ssize_t camsys_on_store(struct device *dev, struct device_attribute *a,
			       const char *buf, size_t n)
{
	struct vcp *p = dev_get_drvdata(dev);
	bool v;
	int i, ret = 0;

	if (kstrtobool(buf, &v))
		return -EINVAL;
	mutex_lock(&p->lock);
	if (v && !p->sys_on) {
		ret = pm_runtime_resume_and_get(dev);
		if (!ret) {
			for (i = 0; i < p->nsys; i++) {
				ret = clk_prepare_enable(p->sys[i]);
				if (ret) {
					while (i--)
						clk_disable_unprepare(p->sys[i]);
					pm_runtime_put(dev);
					break;
				}
			}
			p->sys_on = !ret;
			if (p->sys_on) {
				struct arm_smccc_res res;

				i = cam_map_buffer(dev);
				if (i)
					dev_err(dev, "camera buffer mapping: %d\n", i);
				/*
				 * The hypervisor owns the multimedia IOMMU table: have it
				 * map the camera buffer 1:1, as the display driver does.
				 */
				arm_smccc_smc(0xbb00ffa5, 0xc8000, 0xcc000, 0, 0, 0, 0, 0, &res);
				dev_info(dev, "hyp-mmu ffa5 -> %#lx\n", res.a0);
				arm_smccc_smc(0xbb00ffa7, 0xc8000000, 0xcc000000, 0, 0, 0, 0, 0, &res);
				dev_info(dev, "hyp-mmu ffa7 -> %#lx\n", res.a0);
			}
		}
	} else if (!v && p->sys_on) {
		for (i = p->nsys - 1; i >= 0; i--)
			clk_disable_unprepare(p->sys[i]);
		pm_runtime_put(dev);
		p->sys_on = false;
	}
	mutex_unlock(&p->lock);
	return ret ? ret : n;
}
static DEVICE_ATTR_RW(camsys_on);

static DEVICE_ATTR(cam0_power, 0644, power_show, power_store);
static DEVICE_ATTR(cam1_power, 0644, power_show, power_store);
static DEVICE_ATTR(cam2_power, 0644, power_show, power_store);

static struct attribute *vcp_attrs[] = {
	&dev_attr_cam0_power.attr, &dev_attr_cam1_power.attr,
	&dev_attr_cam2_power.attr, &dev_attr_raw.attr, &dev_attr_camsys_on.attr, NULL,
};
ATTRIBUTE_GROUPS(vcp);

static int vcp_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct vcp *p;
	char n[32];
	int i;

	p = devm_kzalloc(dev, sizeof(*p), GFP_KERNEL);
	if (!p)
		return -ENOMEM;
	p->dev = dev;
	mutex_init(&p->lock);
	platform_set_drvdata(pdev, p);

	p->pctl = devm_pinctrl_get(dev);
	if (IS_ERR(p->pctl))
		return PTR_ERR(p->pctl);
	p->mclk24 = devm_clk_get(dev, "mclk24");
	if (IS_ERR(p->mclk24))
		return dev_err_probe(dev, PTR_ERR(p->mclk24), "mclk24\n");
	p->iovdd = devm_gpiod_get(dev, "iovdd", GPIOD_OUT_LOW);
	if (IS_ERR(p->iovdd))
		return dev_err_probe(dev, PTR_ERR(p->iovdd), "iovdd\n");

	for (i = 0; i < 4; i++) {
		snprintf(n, sizeof(n), "tg%d", i);
		p->tg[i] = devm_clk_get(dev, n);
		if (IS_ERR(p->tg[i]))
			return dev_err_probe(dev, PTR_ERR(p->tg[i]), "%s\n", n);
	}

	i = devm_pm_runtime_enable(dev);
	if (i)
		return i;
	if (of_count_phandle_with_args(dev->of_node, "camsys-clocks", "#clock-cells") > NSYS)
		return dev_err_probe(dev, -EINVAL, "too many camsys-clocks\n");
	for (i = 0; i < NSYS; i++) {
		struct of_phandle_args args;

		if (of_parse_phandle_with_args(dev->of_node, "camsys-clocks",
					       "#clock-cells", i, &args))
			break;
		p->sys[i] = of_clk_get_from_provider(&args);
		of_node_put(args.np);
		if (IS_ERR(p->sys[i]))
			return dev_err_probe(dev, PTR_ERR(p->sys[i]), "camsys clk %d\n", i);
		p->nsys++;
	}

	for (i = 0; i < NCAM; i++) {
		struct vcam *c = &p->cam[i];

		snprintf(n, sizeof(n), "cam%d_mclk", i);
		c->mclk_on = pinctrl_lookup_state(p->pctl, n);
		snprintf(n, sizeof(n), "cam%d_mclk_off", i);
		c->mclk_off = pinctrl_lookup_state(p->pctl, n);
		if (IS_ERR(c->mclk_on) || IS_ERR(c->mclk_off))
			return dev_err_probe(dev, -EINVAL, "pinctrl cam%d\n", i);
		snprintf(n, sizeof(n), "cam%d-rst", i);
		c->rst = devm_gpiod_get(dev, n, GPIOD_OUT_LOW);
		if (IS_ERR(c->rst))
			return dev_err_probe(dev, PTR_ERR(c->rst), "%s\n", n);
		snprintf(n, sizeof(n), "cam%d-avdd", i);
		c->avdd = devm_gpiod_get(dev, n, GPIOD_OUT_LOW);
		if (IS_ERR(c->avdd))
			return dev_err_probe(dev, PTR_ERR(c->avdd), "%s\n", n);
		if (i == 0) {
			c->ois = devm_gpiod_get(dev, "cam0-ois", GPIOD_OUT_LOW);
			if (IS_ERR(c->ois))
				return PTR_ERR(c->ois);
			c->dvdd = devm_regulator_get(dev, "cam0-dvdd");
			c->af = devm_regulator_get(dev, "cam0-af");
		} else if (i == 1) {
			c->dvdd = devm_regulator_get(dev, "cam1-dvdd");
		} else {
			c->dvdd_gpio = devm_gpiod_get(dev, "cam2-dvdd", GPIOD_OUT_LOW);
			if (IS_ERR(c->dvdd_gpio))
				return PTR_ERR(c->dvdd_gpio);
			c->af = devm_regulator_get(dev, "cam2-af");
		}
		if (c->dvdd && IS_ERR(c->dvdd))
			return dev_err_probe(dev, PTR_ERR(c->dvdd), "dvdd%d\n", i);
		if (c->af && IS_ERR(c->af))
			return dev_err_probe(dev, PTR_ERR(c->af), "af%d\n", i);
		pinctrl_select_state(p->pctl, c->mclk_off);
	}
	dev_info(dev, "ready: echo 1 > camN_power\n");
	return 0;
}

static void vcp_remove(struct platform_device *pdev)
{
	struct vcp *p = platform_get_drvdata(pdev);
	int i;

	for (i = 0; i < NCAM; i++)
		cam_off(p, i);
}

static const struct of_device_id vcp_of[] = { { .compatible = "vegas,cam-power" }, {} };
MODULE_DEVICE_TABLE(of, vcp_of);

static struct platform_driver vcp_driver = {
	.probe = vcp_probe,
	.remove = vcp_remove,
	.driver = { .name = "vegas-cam-power", .of_match_table = vcp_of,
		    .dev_groups = vcp_groups },
};
module_platform_driver(vcp_driver);
MODULE_DESCRIPTION("Vegas camera power sequencer");
MODULE_LICENSE("GPL");
