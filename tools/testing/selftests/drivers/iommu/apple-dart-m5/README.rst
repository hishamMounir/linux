Experimental M5 retained DCP buffer API
=====================================

This draft adds an explicit experiment API inside the existing Apple DART
provider. It is restricted to the reviewed J704/T8142 DCP provider, disabled DCP
consumer and freshly supplied public retention declarations. It does not bind
or start DCP, import a firmware address space or provide a production DRM API.

Preparation uses the resolved Linux DMA coherence policy on provider and client.
Testing the raw ``dma-coherent`` property is insufficient: arm64 may resolve a
coherent policy when CLIDR_EL1.LoC is zero even without that property.

Preparation/status/release do not access borrowed page-table memory. A separate
explicit publication operation attempts one zero-only CAS at fixed root slot
1024 on CPU0, then readback and a SID23 flush. Any publication pins the owner,
pages, mappings and runtime power reference. Published storage is not released.
Additional SYSLOG, IOMFB and AFK profiles update only the experiment's own L2.
Their outer guards remain unmapped. Partial publication or failed flush pins
the affected resources and refuses further buffer additions.

CPU validation
--------------

From the kernel source root::

    python3 tools/testing/selftests/drivers/iommu/apple-dart-m5/run.py

A C compiler with AddressSanitizer and UndefinedBehaviorSanitizer is required.
The runner extracts the actual policy/helper and API declarations from the
production files into a temporary directory. Inert stubs exercise coherence and
declaration refusals, PM/allocation/DMA failure cleanup, occupied-root and CPU
checks, publication pinning, guard checks, all three additional buffer profiles
and the failed-flush lifetime rule. It performs no target access or module load.

Evidence and limits
-------------------

The exact driver/header in this patch built in the public13 ARM64 kernel based
on GravityLinux/linux 40e3c40a16ca32af02480493ee926395ae631f19. That kernel also
passed a separate CPU/USB-only RAM boot: 343 contiguous kernel log records,
live nonce-bound USB noop and a verified single return to the guarded proxy.
That boot did not invoke this DART API or load a DCP consumer.

This implementation's native admission, publication and DCP DMA remain untested.
Earlier RAM experiments used a different transport implementation; their DMA
results do not qualify these new normal-provider APIs. No framebuffer update,
firmware 27.3 display protocol or refresh-rate support is established here.

Keep this PR draft pending native admission and lifetime/reset qualification,
concurrency and API review, DT binding review, and normal kernel style cleanup.
The fixed nodes, slot, SID, profiles and retention properties are experiment
constraints rather than a proposed general device-tree or userspace ABI.
