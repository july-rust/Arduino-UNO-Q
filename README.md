# Arduino-UNO-Q

Arduino UNO Q Learning and Development

GitHub에서 소스 코드를 관리하고 UNO Q에서 실행하는 실습 저장소입니다. Mac에서는 Chrome과 기본 터미널을 사용합니다.

## 소스 동기화

UNO Q에 SSH로 접속한 뒤 기존 복제본에서 실행하세요.

```sh
cd ~/GitHub/Arduino-UNO-Q &&
git pull --ff-only origin main &&
sh tools/check-sync.sh
```

`PASS`가 표시되면 현재 브랜치와 작업 상태가 확인된 것입니다. 점검 스크립트는 로컬에 기록된 `origin/main`과 비교하므로 최신 상태를 확인할 때는 위 명령을 순서대로 실행하세요. 변경 사항이 있으면 `git status`로 먼저 확인하세요.

## 프로젝트 구성

| 경로 | 용도 |
| --- | --- |
| [apps/](apps/) | 실습별 App Lab 소스와 실행 안내 |
| [tools/check-sync.sh](tools/check-sync.sh) | 원격 저장소 주소, 브랜치, 커밋 및 작업 폴더 점검 |
| `~/ArduinoApps/` | UNO Q에서 App Lab이 관리하는 실행 프로젝트 |

소스 동기화는 실행 중인 앱과 MCU 펌웨어를 변경하지 않습니다. 공개 저장소에 비밀번호, 개인 키, 토큰, 장치별 설정을 올리지 마세요.
