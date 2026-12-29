// SPDX-License-Identifier: GPL-2.0
/*
 * Standard Linux modem ports for the built-in MediaTek modem.
 *
 * The CCCI driver offers the modem's channels as its own character devices,
 * which no standard program looks for. This module presents them through the
 * WWAN framework, the way t7xx does for MediaTek's PCIe modems: the command
 * channel becomes an AT port, and the network interfaces are placed under the
 * same device, so ModemManager sees one modem.
 *
 * A channel is only taken while its port is open. While /dev/ttyC0 is in use,
 * opening the AT port gives -EBUSY, and the other way round.
 */
#include <linux/kthread.h>
#include <linux/module.h>
#include <linux/netdevice.h>
#include <linux/platform_device.h>
#include <linux/rtnetlink.h>
#include <linux/sched/signal.h>
#include <linux/skbuff.h>
#include <linux/wwan.h>

/* from the CCCI driver */
int mtk_ccci_request_port(char *name);
int mtk_ccci_open_port(int index);
int mtk_ccci_release_port(int index);
int mtk_ccci_send_data(int index, const char *buf, int size);
int mtk_ccci_read_data(int index, char *buf, size_t count);

#define RX_SIZE		3584
#define TX_CHUNK	2048	/* well below the channel's packet size */
#define NUM_NETDEVS	4	/* data connections; the rest is for tethering */

struct ccci_wwan {
	struct device *dev;
	struct wwan_port *at;
	struct task_struct *rx;
	int channel;
	struct device *moved[NUM_NETDEVS];
};

static struct platform_device *ccci_wwan_pdev;

static int ccci_wwan_rx(void *data)
{
	struct wwan_port *port = data;
	struct ccci_wwan *cw = wwan_port_get_drvdata(port);
	struct sk_buff *skb;
	char *buf;
	int n;

	buf = kmalloc(RX_SIZE, GFP_KERNEL);

	/* the read below sleeps until there is data; the signal ends it */
	allow_signal(SIGTERM);
	while (!kthread_should_stop()) {
		if (!buf || signal_pending(current)) {
			set_current_state(TASK_INTERRUPTIBLE);
			if (!kthread_should_stop()) {
				flush_signals(current);
				schedule_timeout(HZ / 10);
			}
			__set_current_state(TASK_RUNNING);
			continue;
		}
		n = mtk_ccci_read_data(cw->channel, buf, RX_SIZE);
		if (n == -EINTR)
			continue;
		if (n <= 0) {		/* the modem is not running */
			schedule_timeout_interruptible(HZ);
			continue;
		}
		skb = alloc_skb(n, GFP_KERNEL);
		if (!skb)
			continue;
		skb_put_data(skb, buf, n);
		wwan_port_rx(port, skb);
	}
	kfree(buf);
	return 0;
}

static int ccci_wwan_start(struct wwan_port *port)
{
	struct ccci_wwan *cw = wwan_port_get_drvdata(port);
	struct task_struct *rx;
	int ret;

	ret = mtk_ccci_open_port(cw->channel);
	if (ret)
		return ret;

	rx = kthread_run(ccci_wwan_rx, port, "ccci_wwan_at");
	if (IS_ERR(rx)) {
		mtk_ccci_release_port(cw->channel);
		return PTR_ERR(rx);
	}
	cw->rx = get_task_struct(rx);
	return 0;
}

static void ccci_wwan_stop(struct wwan_port *port)
{
	struct ccci_wwan *cw = wwan_port_get_drvdata(port);

	send_sig(SIGTERM, cw->rx, 1);
	kthread_stop(cw->rx);
	put_task_struct(cw->rx);
	cw->rx = NULL;
	mtk_ccci_release_port(cw->channel);
}

/* Called from write(), so waiting for room in the channel is fine. */
static int ccci_wwan_tx(struct wwan_port *port, struct sk_buff *skb)
{
	struct ccci_wwan *cw = wwan_port_get_drvdata(port);
	unsigned int done = 0;
	int n;

	if (skb_linearize(skb))
		return -ENOMEM;
	while (done < skb->len) {
		n = mtk_ccci_send_data(cw->channel, skb->data + done,
				       min_t(unsigned int, skb->len - done, TX_CHUNK));
		if (n <= 0)
			return n == -ENODEV ? n : -EIO;
		done += n;
	}
	consume_skb(skb);
	return 0;
}

static const struct wwan_port_ops ccci_wwan_ops = {
	.start = ccci_wwan_start,
	.stop = ccci_wwan_stop,
	.tx = ccci_wwan_tx,
};

/* The interfaces have no parent of their own; put them next to the AT port. */
static void ccci_wwan_adopt(struct ccci_wwan *cw, struct device *parent)
{
	struct net_device *ndev;
	char name[IFNAMSIZ];
	int i, ret;

	for (i = 0; i < NUM_NETDEVS; i++) {
		if (parent) {
			snprintf(name, sizeof(name), "ccmni%d", i);
			ndev = dev_get_by_name(&init_net, name);
			if (!ndev)
				continue;
			cw->moved[i] = get_device(&ndev->dev);
			dev_put(ndev);
		}
		if (!cw->moved[i])
			continue;
		ret = device_move(cw->moved[i], parent, DPM_ORDER_NONE);
		if (ret)
			dev_warn(cw->dev, "ccmni%d not moved: %d\n", i, ret);
		if (!parent || ret) {
			put_device(cw->moved[i]);
			cw->moved[i] = NULL;
		}
	}
}

static int ccci_wwan_probe(struct platform_device *pdev)
{
	struct ccci_wwan *cw;

	cw = devm_kzalloc(&pdev->dev, sizeof(*cw), GFP_KERNEL);
	if (!cw)
		return -ENOMEM;
	cw->dev = &pdev->dev;
	cw->channel = mtk_ccci_request_port("ttyC0");
	if (cw->channel < 0)
		return -ENODEV;
	platform_set_drvdata(pdev, cw);

	ccci_wwan_adopt(cw, &pdev->dev);
	cw->at = wwan_create_port(&pdev->dev, WWAN_PORT_AT, &ccci_wwan_ops,
				  NULL, cw);
	if (IS_ERR(cw->at)) {
		ccci_wwan_adopt(cw, NULL);
		return PTR_ERR(cw->at);
	}
	return 0;
}

static void ccci_wwan_remove(struct platform_device *pdev)
{
	struct ccci_wwan *cw = platform_get_drvdata(pdev);

	wwan_remove_port(cw->at);
	ccci_wwan_adopt(cw, NULL);
}

static struct platform_driver ccci_wwan_driver = {
	.probe = ccci_wwan_probe,
	.remove = ccci_wwan_remove,
	.driver = { .name = "ccci_wwan" },
};

static int __init ccci_wwan_init(void)
{
	int ret = platform_driver_register(&ccci_wwan_driver);

	if (ret)
		return ret;
	ccci_wwan_pdev = platform_device_register_simple("ccci_wwan", -1, NULL, 0);
	if (IS_ERR(ccci_wwan_pdev)) {
		platform_driver_unregister(&ccci_wwan_driver);
		return PTR_ERR(ccci_wwan_pdev);
	}
	return 0;
}

static void __exit ccci_wwan_exit(void)
{
	platform_device_unregister(ccci_wwan_pdev);
	platform_driver_unregister(&ccci_wwan_driver);
}

module_init(ccci_wwan_init);
module_exit(ccci_wwan_exit);
MODULE_DESCRIPTION("WWAN ports for the MediaTek CCCI modem");
MODULE_LICENSE("GPL");
