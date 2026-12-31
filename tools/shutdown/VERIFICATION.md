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
