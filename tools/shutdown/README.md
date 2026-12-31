# [002-1] eMMC Data Integrity & Filesystem Protection

This update targets the existing UNO Q [002] off wrapper, uno-hold.service and
q_power MCU protocol. It does not install them or modify ordinary poweroff.
Run python3 -B test_guard.py and sudo sh install.sh from this directory.
The installer checks the prior helper digest, verifies the MCU and storage,
then replaces the helper atomically. To roll back while running normally,
copy /usr/local/libexec/uno-hold.002 over the helper via a temporary file
in the same directory and rename it into place.

Run off. Wait for steady OFF for at least five seconds. Dots, missing OFF or
an error mean keep power connected. With steady OFF, user-blue1 off means
normal RO and user-blue1 on means emergency RO (SysRq u). Both paths must
pass the same final checks. The mode is also in /run/uno-storage.mode
until power loss. A fault in the hold phase blocks retries via a volatile
marker. Investigate before restarting. Never repair a mounted filesystem.

The verify action checks the expected live RW mounts and calls syncfs on each.
The check action reports readiness for power removal, normally False while live.
Complete kernel history from sequence zero is required. A wrapped ring buffer
can block shutdown even on a healthy disk. EXT4 counters, kernel messages and
syncfs are complementary and cannot prove physical NAND integrity. Verification
uses the current mount namespace. Do not attach extra storage during shutdown.
See https://man7.org/linux/man-pages/man2/sync.2.html and
https://docs.kernel.org/admin-guide/sysrq.html for syscall and fallback details.
