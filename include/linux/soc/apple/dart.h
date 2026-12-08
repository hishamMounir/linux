/* SPDX-License-Identifier: GPL-2.0-only OR MIT */
#ifndef _LINUX_APPLE_DART_H_
#define _LINUX_APPLE_DART_H_

#include <linux/types.h>

struct device;

/* Caller holds client runtime power and has stopped every DMA issuer. */
int apple_dart_retained_streams(struct device *dev, bool enable);
int apple_dart_retained_state(struct device *dev, u32 *enabled);

/* Snapshot the cumulative number of errors on the consumer's DART streams. */
int apple_dart_fault_count(struct device *dev, u64 *count);

/* SPDX-License-Identifier: GPL-2.0-only */
/* Deliberately test-specific. No generic attach/import/unmap interface. */
struct module;
struct apple_dart_m5_test;
struct apple_dart_m5_declaration {
	u64 pool_start, pool_end, root, preallocated_l2;
	u64 vm_base, vm_size;
};
struct apple_dart_m5_status {
	u64 iova, device_dva, buffer_pa, leaf_pa, fault_count;
	u32 guard_bad;
	bool published, readback, flushed, buffer_error;
};
/* Caller supplies freshly parsed, allowlisted public ADT declarations and
 * an unattached root device. prepare does not access page-table memory.
 * Successful publication permanently pins module, pages and PM reference;
 * release then refuses. A physical reboot is required before reclamation.
 */
int apple_dart_m5_test_prepare(struct device *provider, struct device *client,
	struct module *owner, const struct apple_dart_m5_declaration *declaration,
	struct apple_dart_m5_test **test, u32 *admission_stage);
int apple_dart_m5_test_publish(struct apple_dart_m5_test *test,
	struct apple_dart_m5_status *status);
int apple_dart_m5_test_status(struct apple_dart_m5_test *test,
	struct apple_dart_m5_status *status);
int apple_dart_m5_test_release(struct apple_dart_m5_test *test);

/* id0 initial IOREPORT; id1 SYSLOG16KiB; id2 IOMFB1MiB; id3 AFK32KiB.
 * Every buffer has unmapped outer guards. Additional profiles map only on
 * explicit request; any publication pins all associated storage until reset.
 */
struct apple_dart_m5_buffer {
 void *cpu;
 u64 device_dva,physical;
 u32 capacity;
 bool published,complete;
};
int apple_dart_m5_test_buffer(struct apple_dart_m5_test *test,unsigned id,
 struct apple_dart_m5_buffer *view);
int apple_dart_m5_test_add_buffer(struct apple_dart_m5_test *test,unsigned id,
 struct apple_dart_m5_buffer *view);

#endif
