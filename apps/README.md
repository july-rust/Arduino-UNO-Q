# App Lab 실습

## 01 · Color your LEDs

App Lab에 포함된 [Arduino 공식 예제](https://github.com/arduino/app-bricks-examples/tree/main/inspirational/platform_unoq/color-your-leds)를 사용합니다.

1. UNO Q에 연결한 App Lab에서 **Color your LEDs**를 찾아 **Run**을 선택합니다.
2. 같은 네트워크의 Chrome에서 `http://<보드의 IPv4 주소>:7000`을 엽니다. 꺾쇠 부분 전체를 실제 주소로 바꿉니다.
3. LED 1과 2를 개별적으로 켜고 끄며 MPU 제어를 확인합니다.
4. LED 3의 색상 팔레트와 LED 4의 스위치로 MCU 제어를 확인합니다.
5. 실습을 마치면 App Lab에서 **Stop**을 선택합니다.

직접 작성한 앱은 이 폴더 아래에 앱별 하위 폴더로 관리합니다. 위 예제는 App Lab에서 직접 실행합니다.

## [001] Seoul Weather Clock

[SeoulScroll](SeoulScroll/)에서 내장 매트릭스의 날짜·요일·시간과 기온·날씨 두 줄 표시를 관리합니다.

## Project layout

Arduino UNO Q 애플리케이션은 이 저장소의 `apps/<ProjectName>/` 아래에 프로젝트별로 소스와 README를 함께 둡니다. 기존 앱의 기능 추가와 수정은 같은 폴더에서 진행합니다. 프로젝트별 테스트는 `tests/`에서 관리합니다.
