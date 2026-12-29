// SPDX-License-Identifier: GPL-2.0
/*
 * vegas_btstp: Bluetooth HCI driver for the MediaTek MT6835 CONNSYS radio
 * (MT6631 A-die) on mainline Linux, using the WMT/STP stack in wmt_drv.
 *
 * Replaces MediaTek's Android bt_drv_connac1x (/dev/stpbt) plus a userspace
 * vhci bridge: HCI packets travel over the STP "BT" channel in H4 framing.
 * STP "BlueZ mode" hands every received BT payload to our callback.
 *
 * Sound of calls (SCO) does not come that way: the radio puts it in memory of
 * its own and raises an interrupt, see vbt_sco_irq().
 *
 * Copyright (c) 2026 TheRealMatthew4
 */
#include <linux/bitfield.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/skbuff.h>
#include <linux/spinlock.h>
#include <linux/delay.h>
#include <linux/unaligned.h>
#include <linux/workqueue.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/irqdomain.h>
#include <linux/mfd/syscon.h>
#include <linux/of.h>
#include <linux/of_irq.h>
#include <linux/regmap.h>
#include <net/bluetooth/bluetooth.h>
#include <net/bluetooth/hci_core.h>

/* From wmt_drv (wmt_exp.h / stp_exp.h). MTK_WCN_BOOL is an int. */
#define WMTDRV_TYPE_BT	0
#define BT_TASK_INDX	0
extern int mtk_wcn_wmt_func_on(int type);
extern int mtk_wcn_wmt_func_off(int type);
extern int mtk_wcn_stp_send_data(const u8 *buffer, const u32 length, const u8 type);
extern int mtk_wcn_stp_register_if_rx(void (*func)(const u8 *data, int size));
extern void mtk_wcn_stp_set_bluez(int bluez_flag);

#define RX_MAX	(4 + 1024 + 4096)	/* largest H4 packet we accept, plus slack */

static struct hci_dev *vbt_hdev;
static DEFINE_SPINLOCK(rx_lock);
static u8 rx_buf[RX_MAX];
static unsigned int rx_len;
static bool vbt_running;

/*
 * On a link that the other side opened, the firmware uses only small packets
 * until it is told which types it may use. That carries about 86 kbit/s, too
 * little for music. The Bluetooth core names the types only when it opens the
 * link itself, so do it here for the others, as Android does.
 */
static bdaddr_t in_addr;		/* last ACL connection request; rx_lock */
static bool in_valid;			/* rx_lock */
static u16 in_handle[4];		/* links to set up; rx_lock */
static unsigned int in_count;		/* rx_lock */

static void vbt_ptype_work(struct work_struct *work)
{
	struct hci_cp_change_conn_ptype cp;
	struct hci_dev *hdev = vbt_hdev;
	struct sk_buff *skb;

	for (;;) {
		spin_lock_irq(&rx_lock);
		if (!in_count) {
			spin_unlock_irq(&rx_lock);
			return;
		}
		cp.handle = cpu_to_le16(in_handle[--in_count]);
		spin_unlock_irq(&rx_lock);

		cp.pkt_type = cpu_to_le16(hdev->pkt_type & ACL_PTYPE_MASK);
		skb = hci_cmd_sync(hdev, HCI_OP_CHANGE_CONN_PTYPE, sizeof(cp), &cp,
				   HCI_CMD_TIMEOUT);
		if (!IS_ERR(skb))
			kfree_skb(skb);
		else if (PTR_ERR(skb) != -ENODATA)	/* accepted: a status event has no data */
			bt_dev_warn(hdev, "could not set the packet types: %ld", PTR_ERR(skb));
	}
}
static DECLARE_WORK(ptype_work, vbt_ptype_work);

/*
 * Call sound. Every 22.5 ms the radio has 180 bytes for us and wants as many,
 * both in its own memory, and tells the addresses in three registers. This is
 * the hardware that sound/soc/mediatek/common/mtk-btcvsd.c drives; there it is
 * a sound card of encoded packets. Here the bytes become ordinary HCI SCO
 * packets, so that everything above works as with any other radio.
 *
 * The registers are only touched while a call link is up: the bus would hang
 * with the radio off.
 */
#define SCO_REGS	0x18050000
#define SCO_REGS_LEN	0x1000
#define SCO_PKT_R	0x140
#define SCO_PKT_W	0x144
#define SCO_CTL		0x148
#define SCO_CTL_IRQ	BIT(31)
#define SCO_CTL_TYPE	GENMASK(20, 18)
/* tx not ready, rx ready, tx underflow, rx overflow */
#define SCO_CTL_CLEAR	(BIT(21) | BIT(22) | BIT(23) | BIT(24) | SCO_CTL_IRQ)
#define SCO_ASLEEP	0xdeadfeed
#define SCO_MEM		0x18080000
#define SCO_MEM_LEN	0x10000
#define SCO_SPI		130
#define INFRA_MISC	0xf00		/* infracfg_ao: interrupt mask */
#define INFRA_SCO_MASK	BIT(11)

#define SCO_BLOCK	60		/* one mSBC frame */
#define SCO_BURST	180
#define SCO_FIFO	(SCO_BLOCK * 12)

static const struct { u8 len, num; } sco_layout[] = {
	{ 30, 6 }, { 60, 3 }, { 90, 2 }, { 120, 1 }, { 10, 18 }, { 20, 9 },
};

/* an encoded frame of silence; its sequence number is filled in */
static const u8 sco_silence[SCO_BLOCK] = {
	0x01, 0x08, 0xad, 0x00, 0x00, 0xc5, 0x00, 0x00, 0x00, 0x00,
	0x77, 0x6d, 0xb6, 0xdd, 0xdb, 0x6d, 0xb7, 0x76, 0xdb, 0x6d,
	0xdd, 0xb6, 0xdb, 0x77, 0x6d, 0xb6, 0xdd, 0xdb, 0x6d, 0xb7,
	0x76, 0xdb, 0x6d, 0xdd, 0xb6, 0xdb, 0x77, 0x6d, 0xb6, 0xdd,
	0xdb, 0x6d, 0xb7, 0x76, 0xdb, 0x6d, 0xdd, 0xb6, 0xdb, 0x77,
	0x6d, 0xb6, 0xdd, 0xdb, 0x6d, 0xb7, 0x76, 0xdb, 0x6c, 0x00,
};

static struct {
	void __iomem *regs, *mem;
	struct regmap *infra;
	int irq;
	spinlock_t lock;		/* everything below */
	bool on;
	bool transparent;		/* the host encodes (mSBC) */
	u16 handle;
	u8 fifo[SCO_FIFO];
	unsigned int fill;
	unsigned int bursts, short_tx, dropped, bad;
	u32 first_ctl;
} sco = { .lock = __SPIN_LOCK_UNLOCKED(sco.lock) };

/* Blocks whose length is no multiple of 4 lie on the next 4 byte boundary. */
static void sco_copy(void __iomem *mem, u8 *buf, unsigned int type, bool write)
{
	unsigned int len = sco_layout[type].len, i, j;

	for (i = 0; i < sco_layout[type].num; i++) {
		for (j = 0; j < len; j += 2, buf += 2) {
			if (write)
				writew_relaxed(get_unaligned_le16(buf), mem + j);
			else
				put_unaligned_le16(readw_relaxed(mem + j), buf);
		}
		mem += ALIGN(len, 4);
	}
}

static void sco_receive(const u8 *data, unsigned int len)
{
	struct sk_buff *skb = bt_skb_alloc(HCI_SCO_HDR_SIZE + SCO_BLOCK, GFP_ATOMIC);

	if (!skb) {
		vbt_hdev->stat.err_rx++;
		return;
	}
	hci_skb_pkt_type(skb) = HCI_SCODATA_PKT;
	put_unaligned_le16(sco.handle, skb_put(skb, 2));
	skb_put_u8(skb, len);
	skb_put_data(skb, data, len);
	hci_recv_frame(vbt_hdev, skb);
}

static irqreturn_t vbt_sco_irq(int irq, void *data)
{
	u8 rx[SCO_BURST] = { }, tx[SCO_BURST];
	unsigned int type, len, have, i;
	u32 ctl, from, to;

	guard(spinlock_irqsave)(&sco.lock);
	if (!sco.on)
		return IRQ_HANDLED;
	ctl = readl(sco.regs + SCO_CTL);
	if (!sco.bursts++)
		sco.first_ctl = ctl;
	from = readl(sco.regs + SCO_PKT_R);
	to = readl(sco.regs + SCO_PKT_W);
	type = FIELD_GET(SCO_CTL_TYPE, ctl);
	if (ctl == SCO_ASLEEP || from == SCO_ASLEEP || to == SCO_ASLEEP ||
	    !(ctl & SCO_CTL_IRQ) || type >= ARRAY_SIZE(sco_layout)) {
		sco.bad++;
		goto clear;
	}
	len = sco_layout[type].len * sco_layout[type].num;
	from &= SCO_MEM_LEN - 1;
	to &= SCO_MEM_LEN - 1;
	if (max(from, to) + 2 * SCO_BURST > SCO_MEM_LEN) {
		sco.bad++;
		goto clear;
	}

	sco_copy(sco.mem + from, rx, type, false);
	for (i = 0; i < len; i += SCO_BLOCK)
		sco_receive(rx + i, SCO_BLOCK);

	have = min(rounddown(sco.fill, SCO_BLOCK), len);
	memcpy(tx, sco.fifo, have);
	sco.fill -= have;
	memmove(sco.fifo, sco.fifo + have, sco.fill);
	if (have < len)
		sco.short_tx++;
	for (i = have; i < len; i += SCO_BLOCK) {
		if (sco.transparent)
			memcpy(tx + i, sco_silence, SCO_BLOCK);
		else
			memset(tx + i, 0xaa, SCO_BLOCK);
	}
	sco_copy(sco.mem + to, tx, type, true);
clear:
	writel(readl(sco.regs + SCO_CTL) & ~SCO_CTL_CLEAR, sco.regs + SCO_CTL);
	return IRQ_HANDLED;
}

static void vbt_sco_stop(void)
{
	scoped_guard(spinlock_irqsave, &sco.lock) {
		if (!sco.on)
			return;
		sco.on = false;
		regmap_set_bits(sco.infra, INFRA_MISC, INFRA_SCO_MASK);
	}
	disable_irq_nosync(sco.irq);
	bt_dev_info(vbt_hdev, "call sound off: %u bursts, %u without enough to send, %u dropped, %u bad, first %#x",
		    sco.bursts, sco.short_tx, sco.dropped, sco.bad, sco.first_ctl);
}

static void vbt_sco_start(const struct hci_ev_sync_conn_complete *ev)
{
	bt_dev_info(vbt_hdev, "call link: type %u, air mode %u, packets %u/%u, interval %u",
		    ev->link_type, ev->air_mode, le16_to_cpu(ev->rx_pkt_len),
		    le16_to_cpu(ev->tx_pkt_len), ev->tx_interval);
	if (!sco.irq)
		return;
	vbt_sco_stop();			/* one at a time */
	scoped_guard(spinlock_irqsave, &sco.lock) {
		sco.handle = le16_to_cpu(ev->handle);
		sco.transparent = ev->air_mode == 0x03;
		sco.fill = 0;
		sco.bursts = 0;
		sco.short_tx = 0;
		sco.dropped = 0;
		sco.bad = 0;
		sco.on = true;
		regmap_clear_bits(sco.infra, INFRA_MISC, INFRA_SCO_MASK);
	}
	enable_irq(sco.irq);
}

/* A packet from the host, without the packet type */
static void vbt_sco_send(const u8 *data, unsigned int len)
{
	if (len <= HCI_SCO_HDR_SIZE)
		return;
	data += HCI_SCO_HDR_SIZE;
	len -= HCI_SCO_HDR_SIZE;
	guard(spinlock_irqsave)(&sco.lock);
	if (!sco.on || sco.fill + len > SCO_FIFO) {
		sco.dropped++;
		return;
	}
	memcpy(sco.fifo + sco.fill, data, len);
	sco.fill += len;
}

static void vbt_sco_exit(void)
{
	if (sco.irq) {
		free_irq(sco.irq, &sco);
		irq_dispose_mapping(sco.irq);
		sco.irq = 0;
	}
	if (sco.mem)
		iounmap(sco.mem);
	if (sco.regs)
		iounmap(sco.regs);
}

/* Without this everything but calls still works, so failing is not fatal. */
static void vbt_sco_init(void)
{
	struct of_phandle_args args = { .args_count = 4,
		.args = { 0, SCO_SPI, IRQ_TYPE_LEVEL_HIGH, 0 } };
	struct device_node *consys;
	int irq, err;

	sco.infra = syscon_regmap_lookup_by_compatible("mediatek,mt6835-infracfg-ao");
	consys = of_find_compatible_node(NULL, NULL, "mediatek,mt6835-consys");
	args.np = consys ? of_irq_find_parent(consys) : NULL;
	of_node_put(consys);
	if (IS_ERR(sco.infra) || !args.np) {
		pr_warn("vegas_btstp: no call sound: hardware not described\n");
		return;
	}
	irq = irq_create_of_mapping(&args);
	of_node_put(args.np);
	sco.regs = ioremap(SCO_REGS, SCO_REGS_LEN);
	sco.mem = ioremap(SCO_MEM, SCO_MEM_LEN);
	if (!irq || !sco.regs || !sco.mem) {
		pr_warn("vegas_btstp: no call sound: no memory or interrupt\n");
		return;
	}
	regmap_set_bits(sco.infra, INFRA_MISC, INFRA_SCO_MASK);
	err = request_irq(irq, vbt_sco_irq, IRQF_NO_AUTOEN, "vegas_bt_sco", &sco);
	if (err) {
		pr_warn("vegas_btstp: no call sound: interrupt: %d\n", err);
		return;
	}
	sco.irq = irq;
}

/* Called with rx_lock held, for each event before the Bluetooth core gets it. */
static void vbt_watch_links(const u8 *pkt, unsigned int len)
{
	const struct hci_ev_conn_request *req = (const void *)(pkt + 3);
	const struct hci_ev_conn_complete *done = (const void *)(pkt + 3);

	if (pkt[1] == HCI_EV_CONN_REQUEST && len >= 3 + sizeof(*req)) {
		if (req->link_type == ACL_LINK) {
			bacpy(&in_addr, &req->bdaddr);
			in_valid = true;
		}
	} else if (pkt[1] == HCI_EV_CONN_COMPLETE && len >= 3 + sizeof(*done)) {
		if (!in_valid || done->link_type != ACL_LINK || bacmp(&done->bdaddr, &in_addr))
			return;
		in_valid = false;
		if (!done->status && in_count < ARRAY_SIZE(in_handle)) {
			in_handle[in_count++] = le16_to_cpu(done->handle);
			schedule_work(&ptype_work);
		}
	} else if (pkt[1] == HCI_EV_SYNC_CONN_COMPLETE &&
		   len >= 3 + sizeof(struct hci_ev_sync_conn_complete)) {
		const struct hci_ev_sync_conn_complete *ev = (const void *)(pkt + 3);

		if (!ev->status)
			vbt_sco_start(ev);
		else
			bt_dev_info(vbt_hdev, "call link refused: %#x", ev->status);
	} else if (pkt[1] == HCI_EV_DISCONN_COMPLETE &&
		   len >= 3 + sizeof(struct hci_ev_disconn_complete)) {
		const struct hci_ev_disconn_complete *ev = (const void *)(pkt + 3);

		if (sco.on && le16_to_cpu(ev->handle) == sco.handle)
			vbt_sco_stop();
	}
}

/* Length of the complete H4 packet at the start of buf, 0 if more bytes are
 * needed, or -1 if the type byte is not valid. */
static int h4_len(const u8 *b, unsigned int n)
{
	if (n < 1)
		return 0;
	switch (b[0]) {
	case HCI_EVENT_PKT:
		return n < 3 ? 0 : 3 + b[2];
	case HCI_ACLDATA_PKT:
		return n < 5 ? 0 : 5 + get_unaligned_le16(b + 3);
	case HCI_SCODATA_PKT:
		return n < 4 ? 0 : 4 + b[3];
	case HCI_ISODATA_PKT:
		return n < 5 ? 0 : 5 + (get_unaligned_le16(b + 3) & 0x3fff);
	default:
		return -1;
	}
}

static void vbt_deliver(const u8 *pkt, unsigned int len)
{
	struct sk_buff *skb;

	skb = bt_skb_alloc(len - 1, GFP_ATOMIC);
	if (!skb) {
		vbt_hdev->stat.err_rx++;
		return;
	}
	hci_skb_pkt_type(skb) = pkt[0];
	skb_put_data(skb, pkt + 1, len - 1);
	hci_recv_frame(vbt_hdev, skb);
}

/* STP calls this with each BT payload; payloads may split or join packets. */
static void vbt_stp_rx(const u8 *data, int size)
{
	unsigned long flags;
	int need;

	if (!vbt_hdev || size <= 0)
		return;

	spin_lock_irqsave(&rx_lock, flags);
	if (rx_len + size > RX_MAX) {
		bt_dev_err(vbt_hdev, "rx overflow, dropping %u bytes", rx_len);
		rx_len = 0;
		if (size > RX_MAX)
			goto out;
	}
	memcpy(rx_buf + rx_len, data, size);
	rx_len += size;

	while (rx_len) {
		need = h4_len(rx_buf, rx_len);
		if (need < 0) {
			bt_dev_err(vbt_hdev, "bad H4 type %#x, resync", rx_buf[0]);
			rx_len = 0;
			break;
		}
		if (need == 0 || need > rx_len)
			break;
		vbt_hdev->stat.byte_rx += need;
		if (rx_buf[0] == HCI_EVENT_PKT)
			vbt_watch_links(rx_buf, need);
		vbt_deliver(rx_buf, need);
		memmove(rx_buf, rx_buf + need, rx_len - need);
		rx_len -= need;
	}
out:
	spin_unlock_irqrestore(&rx_lock, flags);
}

static int vbt_open(struct hci_dev *hdev)
{
	if (vbt_running)
		return 0;
	spin_lock_irq(&rx_lock);
	rx_len = 0;
	in_valid = false;
	in_count = 0;
	spin_unlock_irq(&rx_lock);

	mtk_wcn_stp_set_bluez(1);
	mtk_wcn_stp_register_if_rx(vbt_stp_rx);
	if (!mtk_wcn_wmt_func_on(WMTDRV_TYPE_BT)) {
		bt_dev_err(hdev, "WMT could not power on Bluetooth");
		mtk_wcn_stp_register_if_rx(NULL);
		mtk_wcn_stp_set_bluez(0);
		return -EIO;
	}
	vbt_running = true;
	return 0;
}

static int vbt_close(struct hci_dev *hdev)
{
	if (!vbt_running)
		return 0;
	vbt_running = false;
	vbt_sco_stop();
	if (sco.irq)
		synchronize_irq(sco.irq);
	mtk_wcn_wmt_func_off(WMTDRV_TYPE_BT);
	mtk_wcn_stp_register_if_rx(NULL);
	mtk_wcn_stp_set_bluez(0);
	return 0;
}

static int vbt_flush(struct hci_dev *hdev)
{
	spin_lock_irq(&rx_lock);
	rx_len = 0;
	spin_unlock_irq(&rx_lock);
	return 0;
}

/* The firmware does not answer Read Synchronization Train Parameters, which
 * BlueZ sends during init; answer it here (as the old vhci bridge did). */
static bool vbt_fake_cmd(struct hci_dev *hdev, struct sk_buff *skb)
{
	static const u8 sync_train_evt[] = {
		0x0e, 0x0b, 0x01, 0x77, 0x0c, 0x00, 0x80, 0x00,
		0x00, 0x00, 0x02, 0x00, 0x00 };
	struct sk_buff *evt;

	if (hci_skb_pkt_type(skb) != HCI_COMMAND_PKT || skb->len < 2 ||
	    get_unaligned_le16(skb->data) != 0x0c77)
		return false;
	evt = bt_skb_alloc(sizeof(sync_train_evt) - 1, GFP_KERNEL);
	if (evt) {
		hci_skb_pkt_type(evt) = HCI_EVENT_PKT;
		skb_put_data(evt, sync_train_evt, sizeof(sync_train_evt));
		hci_recv_frame(hdev, evt);
	}
	return true;
}

static int vbt_send(struct hci_dev *hdev, struct sk_buff *skb)
{
	int tries, sent = 0;

	if (!vbt_running) {
		kfree_skb(skb);
		return -ENETDOWN;
	}
	if (vbt_fake_cmd(hdev, skb)) {
		kfree_skb(skb);
		return 0;
	}

	switch (hci_skb_pkt_type(skb)) {
	case HCI_COMMAND_PKT:
		hdev->stat.cmd_tx++;
		break;
	case HCI_ACLDATA_PKT:
		hdev->stat.acl_tx++;
		break;
	case HCI_SCODATA_PKT:
		hdev->stat.sco_tx++;
		if (!sco.irq)
			break;
		hdev->stat.byte_tx += skb->len;
		vbt_sco_send(skb->data, skb->len);
		kfree_skb(skb);
		return 0;
	}
	memcpy(skb_push(skb, 1), &hci_skb_pkt_type(skb), 1);

	for (tries = 0; tries < 50; tries++) {
		sent = mtk_wcn_stp_send_data(skb->data, skb->len, BT_TASK_INDX);
		if (sent > 0)
			break;
		usleep_range(1000, 2000);	/* STP tx window full */
	}
	if (sent != skb->len) {
		bt_dev_err(hdev, "STP send failed (%d of %u)", sent, skb->len);
		hdev->stat.err_tx++;
		kfree_skb(skb);
		return -EIO;
	}
	hdev->stat.byte_tx += skb->len;
	kfree_skb(skb);
	return 0;
}

static int __init vbt_init(void)
{
	struct hci_dev *hdev;
	int err;

	hdev = hci_alloc_dev();
	if (!hdev)
		return -ENOMEM;
	hdev->bus = HCI_SDIO;	/* on-chip, closest match */
	hdev->open = vbt_open;
	hdev->close = vbt_close;
	hdev->flush = vbt_flush;
	hdev->send = vbt_send;
	vbt_hdev = hdev;
	vbt_sco_init();

	err = hci_register_dev(hdev);
	if (err < 0) {
		vbt_sco_exit();
		vbt_hdev = NULL;
		hci_free_dev(hdev);
		return err;
	}
	return 0;
}

static void __exit vbt_exit(void)
{
	struct hci_dev *hdev = vbt_hdev;

	hci_unregister_dev(hdev);
	vbt_close(hdev);
	cancel_work_sync(&ptype_work);
	vbt_sco_exit();
	vbt_hdev = NULL;
	hci_free_dev(hdev);
}

module_init(vbt_init);
module_exit(vbt_exit);
MODULE_DESCRIPTION("Bluetooth over MediaTek WMT/STP for MT6835 (Moto G Power 2026)");
MODULE_LICENSE("GPL");
MODULE_SOFTDEP("pre: wmt_drv bluetooth");
