# [001-1] Seoul Weather Clock · Two-row display

UNO Q의 13×8 청색 매트릭스에 두 줄을 동시에 표시합니다. 아래 값은 글꼴과 스크롤 시험용 예시이며 실시간 정보는 아직 연결하지 않았습니다.

| 화면 | 위 4행 | 아래 3행 | RGB 표시 | 시간 |
| --- | --- | --- | --- | --- |
| 날짜와 시간 | 2026-12-30 WED | 12:34 | LED3 녹색 | 4.64초 |
| 기온과 날씨 | -3.5°C | SUNNY | LED4 노란색 | 3.84초 |

가운데 한 행은 비우고 각 줄을 80 ms마다 한 열씩 왼쪽으로 이동합니다. 짧은 줄은 같은 화면에서 독립적으로 반복합니다. 두 화면은 8.48초 주기로 교대합니다. 요일은 그레고리력 날짜에서 계산합니다. 윗줄의 ^는 도 기호입니다. 아랫줄의 초소형 글꼴은 현재 시험 문구에 필요한 문자만 지원합니다.

[UNO Q 자료 5장](https://docs.arduino.cc/resources/datasheets/ABX00162-ABX00173-datasheet.pdf)에서 매트릭스와 별도 RGB LED 사양을 확인할 수 있습니다. LED1과 LED2는 변경하지 않습니다.

## Verification

저장소 루트에서 회귀 시험을 실행합니다.

```sh
g++ -std=c++11 -Wall -Wextra -Werror tests/scroll.cpp -o /tmp/check-scroll && /tmp/check-scroll
```

UNO Q에서 Arduino Zephyr 1.1.0과 설치된 RouterBridge를 사용해 빌드합니다.

```bash
libs=()
for f in "$HOME"/.arduino15/internal/*/*/library.properties; do
  if [[ -f "$f" ]]; then libs+=(--library "$(dirname "$f")"); fi
done
arduino-cli compile -b arduino:zephyr:unoq "${libs[@]}" apps/SeoulScroll
```

시리얼 로그의 ROWS는 전환한 화면, previous_ms는 직전 화면의 유지 시간입니다. 첫 행은 시작 시점입니다.

[이전 한 줄 버전 및 속도 측정 기록](https://github.com/july-rust/Arduino-UNO-Q/tree/041958bbd3e3dd794940283c751334473b29929f/apps/SeoulScroll)
