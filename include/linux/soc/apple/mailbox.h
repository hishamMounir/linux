/* SPDX-License-Identifier: GPL-2.0-only OR MIT */
/*
 * Apple mailbox message format
 *
 * Copyright The Asahi Linux Contributors
 */

#ifndef _APPLE_MAILBOX_H_
#define _APPLE_MAILBOX_H_

#include <linux/completion.h>
#include <linux/device.h>
#include <linux/spinlock.h>
#include <linux/types.h>
#include <linux/wait.h>

/* encodes a single 96bit message sent over the single channel */
struct apple_mbox_msg {
	u64 msg0;
	u32 msg1;
};

struct apple_mbox {
	struct device *dev;
	void __iomem *regs;
	const struct apple_mbox_hw *hw;
	bool active;
	/* Owned explicit M5 test claim; normal start refuses while held. */
	void *polled_owner;

	int irq_recv_not_empty;
	int irq_send_empty;

	spinlock_t rx_lock;
	spinlock_t tx_lock;

	/* send-empty interrupt enabled, waiters on tx_wait */
	bool tx_irq_armed;
	wait_queue_head_t tx_wait;

	/** Receive callback for incoming messages */
	void (*rx)(struct apple_mbox *mbox, struct apple_mbox_msg msg, void *cookie);
	void *cookie;
};

struct apple_mbox *apple_mbox_get(struct device *dev, int index);
struct apple_mbox *apple_mbox_get_byname(struct device *dev, const char *name);

int apple_mbox_start(struct apple_mbox *mbox);
void apple_mbox_stop(struct apple_mbox *mbox);
int apple_mbox_disable_recv_fifo(struct apple_mbox *mbox);
int apple_mbox_start_retained(struct apple_mbox *mbox);
void apple_mbox_stop_retained(struct apple_mbox *mbox);
int apple_mbox_poll(struct apple_mbox *mbox);
int apple_mbox_send(struct apple_mbox *mbox, struct apple_mbox_msg msg,
		    bool atomic);

/* Bounded process-context M5 test interface; no IRQ/FIFO reset or DMA. */
#define APPLE_MBOX_POLLED_RX_ENABLED BIT(0)
#define APPLE_MBOX_POLLED_RX_EMPTY BIT(1)
#define APPLE_MBOX_POLLED_TX_FULL BIT(2)
int apple_mbox_polled_claim(struct apple_mbox *mbox, void *owner);
int apple_mbox_polled_status(struct apple_mbox *mbox, void *owner, u32 *status);
int apple_mbox_polled_recv(struct apple_mbox *mbox, void *owner, struct apple_mbox_msg *msg);
int apple_mbox_polled_send(struct apple_mbox *mbox, void *owner, struct apple_mbox_msg msg);
int apple_mbox_polled_release(struct apple_mbox *mbox, void *owner);

#endif
