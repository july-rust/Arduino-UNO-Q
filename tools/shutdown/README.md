# [002-3] LED Matrix Status & Safety Monitoring

Use the paired SeoulScroll sketch and Linux helper. Upgrade from 002-2 only.
Build apps/SeoulScroll per its README, preserve the previous MCU image,
flash and verify the new sketch, then run from tools/shutdown:

    python3 -B -m unittest discover
    sudo sh install.sh
    sudo off --trial

The installer checks protocol 74 and preserves 002-2 in
/usr/local/libexec/uno-backup-002-2. Rollback requires restoring both the
old sketch and the three saved files to the destinations below, followed
by systemctl daemon-reload while fully running. Do not mix versions.

| Matrix | RGB LED4 | Meaning |
| --- | --- | --- |
| Clock or SYNC | dark | Normal application |
| ... | blue | Preparing or awaiting confirmation |
| E1 | red | No arm within 120 s of WAIT |
| E2 | red | No next signal within 1200 ms of arm or heartbeat |
| E3 | red | Unexpected command or sequence during preparation or hold |
| OFF | green | Current shutdown heartbeat confirmed by MCU |

Keep power connected through errors. After an intentional off command,
require steady OFF and green LED4 together for at least five seconds.
The separate Linux user-blue1 LED still reports the RO method as below.
A preflight failure before WAIT is reported on the console. Loss of all
communication cannot identify a specific storage fault on the MCU.

Protocol q_power uses 74 for version, 75 for mode (0 through 5 in order
Clock, Wait, Ready, E1, E2, E3), 71 for WAIT and 0 for cancel. After RO
checks the helper sends 76 followed by 80..111 cyclically. The MCU needs
80, 81 and 82 in order before OFF. The helper requires a matching five-byte
reply within each 250 ms window and re-arms on UART retry. E2 and E3 require
a new arm or WAIT. E1 requires a new WAIT. MCU reset clears authorization.
The protocol assumes trusted local clients. It cannot detect a frozen MCU
or authenticate the caller. OFF means monitored RO hold, with power present.

Host regression from tools/shutdown:

    g++ -std=c++11 -Wall -Werror test_status.cpp -o /tmp/uno-status-test
    /tmp/uno-status-test

## Historical 002-2 procedure

# [002-2] Shutdown Control & Failure Recovery

Upgrade from the verified 002-1 installation only. From tools/shutdown run
`python3 -B -m unittest discover`, then `sudo sh install.sh` and `sudo off --trial`.
Backups are in /usr/local/libexec/uno-backup-002-1. To revert while fully
running with no shutdown pending, restore off to /usr/local/bin, uno-hold to
/usr/local/libexec and uno-hold.service to /etc/systemd/system preserving modes,
then run systemctl daemon-reload as root.

Trial exercises WAIT, temporary Router reset suppression and cancellation.
It may restart Router once after three failed probes, briefly resetting the
MCU and interrupting Bridge clients. Ten unsuccessful probes abort preparation.
Run `off` for actual shutdown. Keep power connected on any error or dots.
Only disconnect after continuous OFF for at least five seconds.

A new invocation cleans up pending preparation when systemd is idle.
If submission is ambiguous, the controller preserves protection while a job
is pending. After acceptance there is no automatic reboot or RW rollback.
A failed storage check stops the heartbeat. UART open and transfer errors
allow up to four consecutive failures with RO checks between attempts.
Individual userspace operations have deadlines. Kernel stalls, a hung systemd
transaction and loss of the MCU cannot be repaired by these timeouts.
If OFF never stabilizes, retain power and inspect the console. Do not force
power removal based on elapsed time. The stock poweroff command is unchanged.

# [002-1] eMMC Data Integrity & Filesystem Protection

This update targets the existing UNO Q [002] off wrapper, uno-hold.service and
q_power MCU protocol. It does not install them or modify ordinary poweroff.
The original installer is available in commit 924178457fb4.
The original installer checks the prior helper digest, verifies the MCU and storage,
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
