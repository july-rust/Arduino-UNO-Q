# [001-2] Seoul Weather Clock · Internet Time Integration

13×8 청색 매트릭스의 두 번째부터 일곱 번째 행에 숫자 3×6, 영문 4×6 글꼴을 한 줄로 표시합니다. 글자는 위아래 한 행씩 비우며 날씨 아이콘은 폭 8~11열, 높이 8행의 영역을 사용합니다. 문자는 1열, 항목은 5열, 반복은 13열 간격입니다.

표시 예시는 **2026-12-30 WED 17:08**입니다. 날짜와 요일은 서울 기준이며 24시간제로 표시합니다. 시간 전달은 2초 간격이며 매 회차의 마지막 빈 화면에서 다음 문구를 준비합니다. 분이 바뀌는 순간에는 진행 중인 문구를 끝까지 표시합니다.

## Time source

UNO Q Linux의 systemd-timesyncd가 인터넷 NTP로 맞춘 시계를 사용합니다. 시스템 시간대와 관계없이 Python이 Asia/Seoul로 변환한 뒤 Arduino Router의 로컬 소켓을 통해 MCU로 보냅니다. 전송값은 YYMMDD × 1440 + 자정 이후 분 수입니다. 지원 연도는 2020~2099입니다.

부팅 후 동기화 기록이 없거나 마지막 동기화가 2시간 이상 지났을 때 전송을 보류합니다. 그 사이에는 Linux 시계로 계속 동작합니다. MCU는 초기 또는 15초 이상 수신이 없을 때 다음 회차에 SYNC를 표시하고 수신이 재개되면 자동 복귀합니다. SYNC는 통신 이상도 포함합니다.

## Run

보드에서 timedatectl timesync-status로 확인하고 아래 빌드 절차와 기존 MCU 업로드 절차를 마친 후 저장소 루트에서 실행합니다. 설치된 Arduino Python 이미지와 Docker를 사용하며 인터넷 연결은 호스트의 NTP 서비스가 담당합니다.

```sh
sh apps/SeoulScroll/start-time.sh
docker logs --tail 5 seoul-time
```

중지는 `docker stop seoul-time`, 기존 컨테이너 재시작은 `docker start seoul-time`입니다. 부팅 자동 시작은 설정하지 않습니다.

## Weather icons

![Weather icon pixels](WeatherIcons.svg)

왼쪽부터 맑음 B(해), 흐림 B(구름), 비 C(우산), 눈 C(눈사람), 뇌우 A(번개), 안개 B(수평선)입니다. 이번 단계에서는 날씨와 기온 예시를 숨깁니다.

## Font comparison

![13×8 screen samples for 2026 and -3.5](FontComparison.svg)

같은 시작 위치에서 13열만 잘라 비교했습니다. 위부터 기존 5×7, 기존 4×6, 현재 숫자 3×6입니다. 문자 사이 한 열을 포함해 202는 11열, -3.5는 12열입니다. 날짜 구분선과 영하 부호는 가로 2점입니다. 그림은 글자 형태를 보여 주며 실제 발광 밝기는 재현하지 않습니다.

## Display settings

SeoulScroll.ino에서 설정을 변경한 후 다시 빌드합니다.

| 설정 | 기본값 | 동작 |
| --- | --- | --- |
| fixedMs | 80 | 80 ms/열, 초당 12.5열, 91열 기준 7.28초 |
| narrowNumbers | true | 숫자 3열, 영문 4열 |
| brightness | 5 | 청색 매트릭스의 3비트 밝기. 0은 소등, 1~6은 단계별 조광, 7은 기존 비트맵 출력 |

[Arduino UNO Q 설명서](https://docs.arduino.cc/tutorials/uno-q/user-manual)의 Dimmable LEDs를 참고하세요. 밝기 코드는 실측 광량 비율과 다를 수 있습니다. 별도 RGB LED3은 녹색, LED4는 꺼집니다.

fixedMs를 0으로 변경하면 기존 100, 120, 140, 160 ms 비교 모드가 실행됩니다. 속도 숫자는 1.6초간 표시됩니다.

## Verification

저장소 루트에서 호스트 시험을 실행합니다.

```sh
g++ -std=c++11 -Wall -Wextra -Werror tests/clock.cpp -o /tmp/check-clock && /tmp/check-clock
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
