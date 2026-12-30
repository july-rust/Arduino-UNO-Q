# [001-1] LED Matrix & Scroll Engine

UNO Q 내장 13×8 매트릭스에 고정 시험 문구 **2026-12-30 12:34 SUNNY -3.5°C**를 표시합니다. 날짜, 시각, 날씨, 기온은 모두 예시입니다. 인터넷 연결과 센서는 사용하지 않습니다.

## Display

- 기본 80 ms/열, 오른쪽에서 왼쪽으로 한 열씩 이동합니다. 161열 한 바퀴는 12.88초입니다.
- 최대 5×7 가변폭 글꼴이며 `^`는 도 기호입니다. 문자 사이 1열, 공백으로 구분한 항목 사이 5열, 반복 사이 13열을 비웁니다.
- `queue()`와 `tick()`은 같은 루프에서 호출합니다. 최대 384열까지 미리 변환하며 잘못된 입력은 기존 예약을 유지합니다. 새 문구는 다음 바퀴에서 교체합니다.
- 두 프레임을 번갈아 작성해 완성된 화면만 전달합니다. millis()의 차로 주기를 계산하며 두 주기 이상 지연되면 한 열만 이동하고 기준 시각을 다시 잡습니다.

## Verification

저장소 루트에서 호스트 회귀 시험을 실행합니다.

```sh
g++ -std=c++11 -Wall -Wextra -Werror tests/scroll.cpp -o /tmp/check-scroll && /tmp/check-scroll
```

UNO Q의 Bash에서 Arduino Zephyr 1.1.0 및 설치된 RouterBridge 라이브러리를 사용합니다.

```bash
libs=()
for f in "$HOME"/.arduino15/internal/*/*/library.properties; do
  if [[ -f "$f" ]]; then libs+=(--library "$(dirname "$f")"); fi
done
arduino-cli compile -b arduino:zephyr:unoq "${libs[@]}" apps/SeoulScroll
```

속도 비교 빌드에는 `--build-property compiler.cpp.extra_flags=-DSCROLL_COMPARE`를 추가합니다. 첫 바퀴 60 ms 이후 40, 50, 60, 70, 80 ms를 각 한 바퀴씩 표시하고 80 ms로 유지합니다. 기본 빌드는 처음부터 80 ms로 유지합니다. `arduino-app-cli monitor`에서 SCROLL 행의 주기, 이동 수, 총 시간, 최소 및 최대 간격을 확인합니다. 이 값은 MCU의 프레임 제출 시점 기준입니다.

## Board test · 2026-12-30 KST

UNO Q, Arduino Zephyr 1.1.0, Arduino_LED_Matrix 0.1.3. 비교 빌드의 MCU 시리얼 로그에서 한 바퀴(161열)씩 측정했습니다.

| 설정 (ms/열) | 최소–최대 (ms) | 한 바퀴 (ms) |
| ---: | ---: | ---: |
| 40 | 39–41 | 6440 |
| 50 | 49–51 | 8051 |
| 60 | 59–61 | 9659 |
| 70 | 69–71 | 11270 |
| 80 | 79–81 | 12880 |

표시 기본값은 사용자 선택에 따라 80 ms/열입니다. 이 시험은 스크롤 주기를 확인하며 광학적 깜빡임이나 LED 주사 주파수를 측정하지 않습니다.
