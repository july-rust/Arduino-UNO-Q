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
