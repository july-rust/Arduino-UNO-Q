# [001-1] Seoul Weather Clock · Centered text

13×8 청색 매트릭스의 두 번째부터 일곱 번째 행에 최대 4×6 글꼴을 한 줄로 표시합니다. 맨 위와 맨 아래는 항상 비웁니다. 문자는 1열, 항목은 5열, 반복은 13열 간격입니다.

**2026-12-30 WED 12:34 SUNNY -3.5°C**는 비교용 고정 문구입니다. 날짜에서 요일을 계산하며 인터넷 조회는 아직 수행하지 않습니다. 입력 문자열의 ^는 도 기호입니다.

## Default speed

기본값은 사용자 선택에 따라 100 ms/열(10열/초)입니다. 속도 안내 없이 16초마다 문구가 반복됩니다. LED3은 녹색, LED4는 SUNNY에 맞춰 노란색입니다.

## Speed trials

비교 모드에서는 속도 숫자를 1.6초간 고정 표시한 뒤 같은 문구를 오른쪽에서 왼쪽으로 한 번씩 이동합니다. 마지막 속도가 끝나면 처음부터 반복합니다. LED4는 SUNNY 문구를 포함한 시험 중 노란색이며 속도 숫자를 표시할 때는 꺼집니다.

| 숫자 (ms/열) | LED3 | 160열 이동 시간 |
| ---: | --- | ---: |
| 100 | 녹색 | 16.0초 |
| 120 | 청록색 | 19.2초 |
| 140 | 파란색 | 22.4초 |
| 160 | 자홍색 | 25.6초 |

한 세트의 설계 시간은 89.6초입니다. SeoulScroll.ino의 fixedMs가 0이면 비교 모드이며 양수로 변경하면 속도 표시 없이 해당 간격으로 반복합니다.

## Verification

저장소 루트에서 호스트 시험을 실행합니다.

```sh
g++ -std=c++11 -Wall -Wextra -Werror tests/scroll.cpp -o /tmp/check-scroll && /tmp/check-scroll
```

UNO Q의 Bash에서 Arduino Zephyr 1.1.0과 설치된 RouterBridge를 사용해 빌드합니다.

```bash
libs=()
for f in "$HOME"/.arduino15/internal/*/*/library.properties; do
  if [[ -f "$f" ]]; then libs+=(--library "$(dirname "$f")"); fi
done
arduino-cli compile -b arduino:zephyr:unoq "${libs[@]}" apps/SeoulScroll
```

시리얼 로그의 CENTER 행은 직전에 마친 문구의 열 간격, 전체 이동 수, 경과 시간(ms)입니다. 속도 안내 시간은 제외합니다.
