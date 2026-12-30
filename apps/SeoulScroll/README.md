# [001-1] Seoul Weather Clock · Centered text

13×8 청색 매트릭스의 두 번째부터 일곱 번째 행에 숫자 3×6, 영문 4×6 글꼴을 한 줄로 표시합니다. 글자는 위아래 한 행씩 비우며 날씨 아이콘은 폭 8~11열, 높이 8행의 영역을 사용합니다. 문자는 1열, 항목은 5열, 반복은 13열 간격입니다.

**2026-12-30 WED 12:34 ☀ -3.5°C**는 비교용 고정 문구입니다. 날짜에서 요일을 계산하며 인터넷 조회는 아직 수행하지 않습니다. 입력 문자열의 ^는 도 기호입니다.

## Weather icons

![Weather icon pixels](WeatherIcons.svg)

왼쪽부터 맑음 B(해), 흐림 B(구름), 비 C(우산), 눈 C(눈사람), 뇌우 A(번개), 안개 B(수평선)입니다. 실제 매트릭스에는 아이콘만 표시합니다. 시험 문구는 seoul::Sun으로 고정되어 있습니다.

## Font comparison

![13×8 screen samples for 2026 and -3.5](FontComparison.svg)

같은 시작 위치에서 13열만 잘라 비교했습니다. 위부터 기존 5×7, 기존 4×6, 현재 숫자 3×6입니다. 문자 사이 한 열을 포함해 202는 11열, -3.5는 12열입니다. 날짜 구분선과 영하 부호는 가로 2점입니다. 그림은 글자 형태를 보여 주며 실제 발광 밝기는 재현하지 않습니다.

## Display settings

SeoulScroll.ino에서 설정을 변경한 후 다시 빌드합니다.

| 설정 | 기본값 | 동작 |
| --- | --- | --- |
| fixedMs | 80 | 80 ms/열, 초당 12.5열, 131열에 10.48초 |
| narrowNumbers | true | 숫자 3열, 영문 4열 |
| brightness | 5 | 청색 매트릭스의 3비트 밝기. 0은 소등, 1~6은 단계별 조광, 7은 기존 비트맵 출력 |

[Arduino UNO Q 설명서](https://docs.arduino.cc/tutorials/uno-q/user-manual)의 Dimmable LEDs를 참고하세요. 밝기 코드는 실측 광량 비율과 다를 수 있습니다. 별도 RGB LED3은 녹색, LED4는 맑음 예시에 맞춰 노란색입니다.

fixedMs를 0으로 변경하면 기존 100, 120, 140, 160 ms 비교 모드가 실행됩니다. 속도 숫자는 1.6초간 표시됩니다.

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
