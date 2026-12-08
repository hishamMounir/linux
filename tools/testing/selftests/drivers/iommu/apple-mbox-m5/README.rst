Experimental M5 retained mailbox polling
=======================================

This draft provides an explicit polled claim on an idle T8142 ASC mailbox.
It is intended for bounded DCP management experiments while retaining the
firmware-created hardware state. Normal start refuses an existing polled owner.
Claim holds a runtime PM reference and rejects active receivers, cookies,
armed TX interrupts, incompatible providers and duplicate owners.

Each receive or send handles at most one message. A full TX FIFO returns
``-EAGAIN``; the caller must impose its own attempt and time bounds. The API
does not enable interrupts, reset FIFOs, change CPU RUN or touch a DART.
Release requires the same owner and drops the PM reference.

CPU validation
--------------

From the kernel source root::

    python3 tools/testing/selftests/drivers/iommu/apple-mbox-m5/run.py

A C compiler with AddressSanitizer and UndefinedBehaviorSanitizer is required.
The runner extracts the actual helper from the production driver and compiles
it against inert stubs. Tests cover claim/PM failure, owner rejection, one-message
receive/send bounds, full FIFO refusal, absence of control writes and release.

Native evidence and limits
--------------------------

The same provider code passed one bounded normal-Linux management handshake
with DCP on public11: RTKit version12, both endpoint-map chunks complete,
IOMFB advertisement present, three receives/four sends/four attempts, zero
protocol errors. Mailbox IRQ counts stayed zero; temporary consumer resources
were cleaned up with no kernel warning headers. The full endpoint bitmap was
not persisted, so this does not prove advertisement of each later endpoint.

The provider code also built in public13. Its separate CPU/USB RAM boot did not
send DCP messages and is not a second management-handshake result.

No application endpoint startup, DCP buffer mapping, firmware 27.3 display
protocol or framebuffer update is qualified. Keep this PR draft pending review
of claim/start/stop concurrency and provider removal, integration of the test
runner into kselftest, API shape and normal kernel style cleanup. The CPU stubs
do not establish concurrent-caller correctness or hardware register safety.
