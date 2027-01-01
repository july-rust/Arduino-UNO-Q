# [001-4] Seoul Weather Clock · Final Integration & Verification

## [003] Night Mode & Hourly Fireworks

서울 시간 23:30부터 다음 날 05:30 직전까지 매트릭스를 끕니다. 최초 시각 수신 전이나 마지막 동기화 후 24시간이 지나면 야간 여부를 알 수 없어 SYNC만 스크롤합니다. 시각을 받으면 바로 야간 소등 조건을 적용합니다. Wi-Fi 상태 LED와 시각·날씨 수신은 계속 동작합니다. 종료 및 오류 표시는 항상 우선합니다.

06시부터 23시까지 매 정각 첫 1초 안에 한 번씩 불꽃 4발을 4초간 표시합니다. 이후와 05:30에는 최신 시각·날씨로 스크롤을 처음부터 시작합니다.

13×8 청색 매트릭스의 두 번째부터 일곱 번째 행에 숫자 3×6, 영문 4×6 글꼴을 한 줄로 표시합니다. 글자는 위아래 한 행씩 비우며 날씨 아이콘은 폭 8~11열, 높이 8행의 영역을 사용합니다. 문자는 1열, 날짜와 요일 사이는 2열, 그 밖의 항목 사이는 5열, 반복은 13열 간격입니다.

표시 예시는 **2026-12-30 WED 21:48 ☁ 2.7°C**입니다. 날짜와 요일은 서울 기준이며 24시간제로 표시합니다. MCU가 자체 시계를 진행하며 매 회차의 마지막 빈 화면에서 다음 문구를 준비합니다. 분이 바뀌는 순간에는 진행 중인 문구를 끝까지 표시합니다.

## Time source

UNO Q Linux의 systemd-timesyncd가 인터넷 NTP로 맞춘 시계를 사용합니다. 시스템 시간대와 관계없이 Python이 Asia/Seoul로 변환한 뒤 Arduino Router의 로컬 소켓을 통해 MCU로 보냅니다. 전송값은 YYYYMMDD와 자정 이후 밀리초입니다. 지원 연도는 2020~2099입니다. OS의 NTP 조회 간격은 변경하지 않습니다.

부팅 후 첫 NTP 동기화 기록을 확인하면 즉시 전송하고 120초 뒤 Linux와 MCU 경과 시간의 차이를 측정합니다. 이후 매 보정 시 상대 오차의 절댓값에 두 통신 왕복 시간의 평균과 2 ms를 더해 보수적으로 예측합니다. 다음 주기는 측정 구간 × 500 ms / 예측 오차이며 300~3600초 범위로 제한합니다. 목표 500 ms는 표시 지연이나 절대 시각 정확도를 보장하는 수치가 아닙니다. clock.py의 CALIBRATE, MIN_INTERVAL, MAX_INTERVAL, TARGET_MS로 조정합니다.

부팅 직후 NTP 동기화 여부를 1초마다 로컬에서 확인합니다. 마지막 NTP 기록이 2시간 이상 지나면 새 기록을 기다립니다. MCU 통신에 실패하면 5초부터 최대 5분 간격으로 재시도합니다. MCU는 수신한 기준 시각부터 24시간까지 독립 동작하며 그 이후 또는 초기 수신 전에는 SYNC를 표시합니다. MCU만 리셋하면 다음 보정 때까지 SYNC가 표시될 수 있습니다.

## Run

보드에서 timedatectl timesync-status로 확인하고 아래 빌드 절차와 기존 MCU 업로드 절차를 마친 후 저장소 루트에서 실행합니다. 설치된 Arduino Python 이미지와 Docker를 사용하며 인터넷 연결은 호스트의 NTP 서비스가 담당합니다.

```sh
sh apps/SeoulScroll/start-time.sh
docker logs --tail 5 seoul-time
```

기존 버전은 먼저 docker stop seoul-time 후 docker rename seoul-time seoul-time-backup으로 보존할 수 있습니다. 새 버전은 중지 시 컨테이너가 제거되므로 재시작할 때 같은 스크립트를 실행합니다. 부팅 시 실행하려면 사용자 crontab에 다음 항목을 한 번 등록합니다. Docker와 라우터가 준비될 때까지 기다립니다.

```cron
@reboot /bin/sh "$HOME/GitHub/Arduino-UNO-Q/apps/SeoulScroll/start-time.sh"
```

## SYNC status

시각이 유효할 때 Wi-Fi 연결 단절 또는 날씨 조회 실패를 감지하면 다음 스크롤부터 날씨 자리에 SYNC를 표시합니다. 정상 관측값을 받으면 자동으로 아이콘과 기온으로 돌아갑니다. 유효한 캐시는 부팅 시 먼저 사용할 수 있습니다. 연결 대기 중에는 1초 간격으로 로컬 무선 상태를 확인합니다. Wi-Fi가 유지된 채 인터넷만 끊기면 다음 날씨 조회가 실패할 때 표시가 바뀝니다. 별도의 인터넷 연결 시험 트래픽은 발생시키지 않습니다.

The seoul_weather RPC reserves [-1, 0, 0] for unavailable data. This status clears the displayed observation without overwriting the cache. A normal observation replaces it.

## Weather icons

![Weather icon pixels](WeatherIcons.svg)

왼쪽부터 맑음 B(해), 흐림 B(구름), 비 C(우산), 눈 C(눈사람), 뇌우 A(번개), 안개 B(수평선)입니다. 시각 다음에 아이콘과 섭씨 기온을 소수 첫째 자리까지 표시합니다. 시리얼의 @ ~ / * ! = 기호는 차례대로 이 여섯 아이콘이며 ^C는 °C입니다.

[네이버 날씨 서울 서초구 잠원동](https://weather.naver.com/today/09650106)의 기상청 현재 날씨와 기온을 사용합니다. 지역 코드 09650106과 행정구역을 확인하고 현재 날씨의 적용 시각을 기준으로 만료 시간을 계산합니다. 시간별 예보와 체감온도는 사용하지 않습니다. 웹페이지 형식이 바뀌면 파서 점검이 필요합니다. 이전 서울 108 관측값은 섞어 쓰지 않습니다.

부팅 후 약 1분간 wlan0이 연결 대기 상태일 때만 NetworkManager에 추가 탐색을 요청합니다. 절전 설정은 유지합니다. NTP 동기화 후 ~/.cache/seoul-weather/jamwon.json의 잠원동 현재 날씨을 검증하여 90분 미만이면 먼저 전송합니다. 이후 네이버 날씨에서 다시 받아 갱신합니다.

시계와 별도로 아래 명령으로 시작합니다. 매시 03분을 목표로 갱신하며 발표 지연 시 5분 뒤, 통신 오류 시 5, 10, 20, 40초 이후 최대 60초 간격으로 재시도합니다. 재시도 대기 중 Wi-Fi 단절을 감지하면 연결 복구 시 즉시 다시 요청합니다. 날씨를 받기 전이나 관측 후 90분이 지나면 다음 표시 회차부터 날씨 자리에 SYNC를 표시합니다. MCU만 재시작하면 다음 전송까지 기다리거나 두 컨테이너를 다시 시작하세요.

```sh
sh apps/SeoulScroll/start-weather.sh
docker logs --tail 5 seoul-weather
```

사용자 crontab에 한 번 추가합니다.

```cron
@reboot /bin/sh "$HOME/GitHub/Arduino-UNO-Q/apps/SeoulScroll/start-weather.sh"
```

## Font comparison

![13×8 screen samples for 2026 and -3.5](FontComparison.svg)

같은 시작 위치에서 13열만 잘라 비교했습니다. 위부터 기존 5×7, 기존 4×6, 현재 숫자 3×6입니다. 문자 사이 한 열을 포함해 202는 11열, -3.5는 12열입니다. 날짜 구분선과 영하 부호는 가로 2점입니다. 그림은 글자 형태를 보여 주며 실제 발광 밝기는 재현하지 않습니다.

## Display settings

SeoulScroll.ino에서 설정을 변경한 후 다시 빌드합니다.

| 설정 | 기본값 | 동작 |
| --- | --- | --- |
| fixedMs | 80 | 80 ms/열, 초당 12.5열, 시계만 88열 7.04초, 맑음 0.9 °C 예시 125열 10.00초 |
| narrowNumbers | true | 숫자 3열, 영문 4열 |
| brightness | 5 | 청색 매트릭스의 3비트 밝기. 0은 소등, 1~6은 단계별 조광, 7은 기존 비트맵 출력 |

[Arduino UNO Q 설명서](https://docs.arduino.cc/tutorials/uno-q/user-manual)의 Dimmable LEDs를 참고하세요. 밝기 코드는 실측 광량 비율과 다를 수 있습니다. 고정 속도에서 LED3과 LED4는 꺼집니다. 속도 비교 모드에서는 LED3이 속도를 표시합니다.

fixedMs를 0으로 변경하면 기존 100, 120, 140, 160 ms 비교 모드가 실행됩니다. 속도 숫자는 1.6초간 표시됩니다.

## Wi-Fi status

Linux 사용자 RGB LED1은 wlan0 연결이 끊기면 빨간색, 연결 후 대기 중에는 초록색입니다. 100 ms마다 송수신 패킷 수를 비교하고 통신이 이어지면 초록색을 100 ms 끄고 100 ms 켭니다. 단발 패킷도 한 번 꺼졌다가 복귀합니다. 운영체제의 백그라운드 트래픽도 포함합니다. Wi-Fi 연결은 carrier와 operstate로 판단하며 외부 인터넷 접속 가능 여부는 검사하지 않습니다.

시계와 독립적으로 동작합니다. 기존 시간 동기화 항목을 유지하고 사용자 crontab에 아래 한 줄을 추가합니다.

```cron
@reboot /usr/bin/flock -n -F "$HOME/.seoul-wifi.lock" /usr/bin/python3 "$HOME/GitHub/Arduino-UNO-Q/apps/SeoulScroll/wifi_led.py"
```

## Verification

저장소 루트에서 Python 3, msgpack, Asia/Seoul 시간대 데이터와 g++가 준비된 호스트로 실행합니다.

```sh
sh tests/verify.sh
```

Python 3종과 C++ 4종을 실행합니다. 통합 시험은 SYNC 상태에서 시각을 수신한 뒤 연말 자정, 날씨 만료, 영하 기온 재수신을 순서대로 재현합니다. 마지막 빈 프레임에서 문구 길이가 바뀌어도 80 ms 간격을 유지하는지 확인합니다.

UNO Q의 Bash에서 Arduino Zephyr 1.1.0과 설치된 RouterBridge를 사용해 빌드합니다.

```bash
libs=()
for f in "$HOME"/.arduino15/internal/*/*/library.properties; do
  if [[ -f "$f" ]]; then libs+=(--library "$(dirname "$f")"); fi
done
arduino-cli compile -b arduino:zephyr:unoq "${libs[@]}" apps/SeoulScroll
```

시리얼 로그의 CENTER 행은 직전에 마친 문구의 열 간격, 전체 이동 수, 경과 시간(ms)입니다. 속도 안내 시간은 제외합니다.

### Historical UNO Q verification (Seoul station 108) · 2026-12-30 KST

실행 소스는 `4228782`입니다. 001-4에서는 시험과 문서만 변경했습니다.

| 항목 | 확인 결과 |
| --- | --- |
| UNO Q 빌드 | 프로그램 91,172 B, 전역 변수 38,396 B |
| 인터넷 시각 | NTP 동기화 확인. 21:20:59 상대 오차 −117.73 ms, 21:28:47 상대 오차 −459.81 ms. 다음 보정 간격은 각각 468초와 497초 |
| 서울 108 | 21시 맑음 0.9 °C 응답 확인. MCU 시리얼에서 21:28 WED, @, 0.9^C 확인 |
| 스크롤 | 125열 × 80 ms, 연속 4회 모두 10,000 ms. 개별 프레임의 지터는 측정하지 않음 |
| Wi-Fi | 연결 상태에서 LED1 적색 0, 녹색 1 확인. 끊김과 점멸은 호스트 시험으로 검증 |
| 자동 시작 | cron과 Docker 활성화, 시간·날씨·Wi-Fi 세 항목 등록 및 실행 확인. 전원 재인가 후 독립 기동은 미측정 |

다시 확인할 때는 보드에서 아래 명령을 실행합니다. 모니터는 Ctrl+C로 종료합니다.

```sh
timedatectl show -p NTPSynchronized
docker logs --tail 3 seoul-time
docker logs --tail 3 seoul-weather
crontab -l | grep SeoulScroll
arduino-app-cli monitor
```
