# [002-4] Final Integration & Hardware Verification

2026-12-31 KST | Arduino UNO Q | a38f4a37d32c22234be7aee31ac691fe1843a73b

## Procedure and evidence

Use the installed off command. After each intentional shutdown wait for
steady OFF and green LED4 together for at least five seconds. Check the
separate user-blue1 LED for normal RO (dark). Keep power connected on
errors. Reconnect USB power manually and validate a fresh Linux boot.
Do not use the stock poweroff command for this procedure.

- Initial trial restored Router and cancelled WAIT in 8.862 s. The live
  version check passed with syncfs on EFI, home and root. All three
  installed files matched Git. Installer shell syntax and the three
  002-2 rollback digests matched. No reinstall or rollback on the live unit.
- Cycle 1: operator confirmed OFF/green and dark user-blue1 before and
  after a 60 min 8 s observation. WebADB sampled device absence approximately
  every two minutes plus a final check. No unintended USB return observed.
  These are discrete observations, not continuous optical or electrical recording.
- Each boot checked the manifest against a fixed SHA-256, then two random
  1 MiB files on separate home and root partitions plus off, uno-hold
  and its service. Both EXT4 counters were zero, Router was active,
  no pending or fault marker or temporary override remained, both Seoul
  containers started automatically and the Git checkout was clean.
  Boot ID prefixes distinguish the runs.

| Cycle | Boot ID prefix | SHA-256 | EXT4 root/home | Apps |
| --- | --- | --- | --- | --- |
| 1 | 73b9a3e5 | 5/5 | 0/0 | 2/2 |
| 2 | 1b5d864f | 5/5 | 0/0 | 2/2 |
| 3 | a6d6b8c9 | 5/5 | 0/0 | 2/2 |
| 4 | 98b8e7b9 | 5/5 | 0/0 | 2/2 |
| 5 | 061110ce | 5/5 | 0/0 | 2/2 |
| 6 | 021a3797 | 5/5 | 0/0 | 2/2 |
| 7 | 1a7bb7ff | 5/5 | 0/0 | 2/2 |
| 8 | ba53b7d9 | 5/5 | 0/0 | 2/2 |
| 9 | 273f53b8 | 5/5 | 0/0 | 2/2 |
| 10 | 64978065 | 5/5 | 0/0 | 2/2 |

Result: 10 consecutive operator-confirmed normal cycles. No unintended
restart observed. After boot 10, Wi-Fi connected, NTP synchronized,
the initial time RPC took 7.80 ms and the Naver/KMA Jamwon 19:00 KST
observation (-0.7 C) was acknowledged after cache and network delivery.
The network fetch took 2.98 s. Earlier transient weather timeouts and
a DNS failure recovered through retries. The test files were removed.

## Regression and limits

- Host: tests/verify.sh passed all seven suites. Host and board passed
  17 shutdown tests each. Wi-Fi LED tests ran on the board. Time and
  weather tests passed using docker exec -i -w / seoul-weather python3 -B -
  with each test supplied on stdin (host Python on UNO Q lacked msgpack).
- C++ test_status passed. An additional host run advanced 14,403 signals
  at simulated 250 ms intervals from zero and near timer rollover.
  Ready persisted at 1199 ms and cleared at 1200 ms. Stale signals could
  not restore it. See 002-3 for the physical E2 test. No live false OFF
  was induced on mounted writable storage.
- Firmware identity uses the unchanged sketch since f92cc61, prior OpenOCD
  verification and live MCU protocol checks. No new flash readback.
  No destructive eMMC faults, live emergency remount or forced power loss.
  Repeated checks cover service startup, with network delivery checked
  separately. They cannot guarantee uninterrupted Wi-Fi or NAND health.

# [002-3] LED Matrix Status & Safety Monitoring

2026-12-31 KST | UNO Q | software a38f4a37d32c22234be7aee31ac691fe1843a73b

- Host and UNO Q passed 17 Python tests each. The host C++ test passed
  sequencing, rollover, deadline and cancellation checks. No native g++
  was installed on the board.
- Arduino CLI compiled SeoulScroll on the UNO Q. Sketch 94356 bytes,
  globals 39764 bytes. OpenOCD verified both images. No sketch changes
  after f92cc61.
- Live Router queries observed 0 -> 1 -> 4 -> 5 -> 0 (WAIT, missing
  heartbeat after arm, new WAIT with invalid sequence, cancellation).
  A separate WAIT test returned 1 -> 3 after 121 seconds -> 0 on cancel.
  These are MCU mode readbacks, not optical measurements.
- A five-byte Router reply arrived in fragments during testing. The
  updated helper accumulates replies under one deadline. Installed helper
  and repository SHA-256 matched 1dc15b2051437c6e291c2f292d014490da51419a8bf3531cf19f5d02059a5d04.
- Final version and storage checks passed. Trial restored Router and
  cancelled WAIT. Actual off disconnected WebADB.
- Operator confirmed steady OFF with LED4 green and user-blue1 dark,
  then cycled USB power. WebADB reconnected. Both EXT4 error counters
  read zero. Router was active. No pending marker or temporary override
  remained. Installed off, uno-hold and service matched the repository.
  seoul-time and seoul-weather started automatically. Wi-Fi was still
  disconnected at the first check with both containers up.
- One physical cycle. No real storage failure, forced power loss or
  emergency remount. No independent measurement of UART timing.

# [002-2] Shutdown Control & Failure Recovery

2026-12-31 KST | UNO Q | software e6e237fa2f5fbfff11f3b25c87dc9a468671e8e3

- Host and board each passed 14 automated tests. These use mocks for faults
  including ambiguous submission, storage errors and UART loss.
- Installed off, uno-hold and uno-hold.service matched the source bytes.
  systemd reported Restart=no and FailureAction=none.
- Normal trial took 8.720 s including WAIT and cancellation.
- A service stop request was cancelled. Excluded from recovery evidence.
- Pausing Router produced real probe timeouts. Router PID changed from 663
  to 2108 and the full trial completed in 37.216 s before the 45 s rescue
  timer. MCU version returned OK and no pending marker remained.
- Live off passed the three-volume preflight and MCU check. WebADB showed
  no device at 23, 42, 61, 79, 99, 118, 136, 155, 176 and 194 s after
  starting observation following disconnect. This is sampled USB evidence.
- Operator reported steady OFF with the blue user LED off (normal RO),
  then cycled USB power. After boot, both EXT4 counters were zero, Router
  was active, seoul-time and seoul-weather were running, and the temporary
  override and pending marker were absent. All three installed files matched.
- One physical cycle. No actual storage fault, emergency remount or permanent
  UART failure was induced. Observation times use the external monitor.
