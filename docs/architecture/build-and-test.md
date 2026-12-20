# 빌드·실행·검증 안내

#82 현재 통합은전체63+전투경계+관련19(추가pixel-text 포함)+클라2=23단계다. `tests/run-pixel-text.cmd`는126개 정수래스터/16px동일문자픽셀일치/좌측이름/프로필90%/원문불변/viewport복원·letterbox누수검사와6크기fixture를제공한다. 오래된결과와현재통합을구분하며 [글자 명세](../specs/pixel-text-rendering.md)에실제결과·한계를기록한다. 아래 #81/#79 등숫자는당시기록이다.

#81 등록 기준: 현재 전체63 회귀(주민 대사 순수94조합 추가), 별도 `run-resident-dialogue-content.cmd`는 생산 어댑터/상태 읽기 불변·응답 우선순위121검사와 기존 본문 영역 font bounds/확인용12렌더다. UI 디자인 검토/승인이 아니다. 통합은63회귀+전투경계+관련18+클라2 =22단계이며 실제 실행 결과는 [대사 명세](../specs/resident-dialogue-content.md)로 구분한다. 아래 #77–79의 숫자는 당시 실행 이력이다.

#79 현재 통합 진입점은 기존 `tests/run-content-queue-checks.cmd` → `run-content-queue-checks.ps1` → `tools/verification-steps.ps1`다. VS x64 환경을 그대로 상속하고 cmd 자식/네이티브 msbuild를 ProcessStartInfo로 실행해 signed ExitCode를 읽는다. 첫 nonzero/시작 오류에서 중단하고 최상위 exit1, 전단계0일 때만 PASS/exit0다. 현재62 회귀+별도 전투 backlog+관련17+클라2 =21 단계이며 실제DB는 없다. stdout/stderr는 단계 로그, 매실행 초기화된 status/단계별 exit/cwd 관련 실행 결과는 `build/tests/resident-queue-summary.json`에 기록한다(진행중 running은 통과 아님). 과거 단계 로그가 남아 있어도 새 summary에 없는 단계는 이번 실행 증거가 아니다. `tests/run-verification-runner.cmd`는 별도 양수7/음수-1073740791/시작오류/공백cwd/후속차단/최상위실패·PASS금지/summary갱신 fixture다. [실행기 명세](../specs/verification-process-runner.md). 임의 장기 프로세스의 강제종료/새 예약 서비스는 제공하지 않는다.

#78 `tests/run-server-combat-boundary.cmd`는 DB 대역 실제 IOCP 4worker/4peer에 무관한 MOVE160개를 송신하고10회 전투 검증을 반복한다. 공격 뒤 고유 이동 토큰 응답을3초 absolute deadline까지 읽고, 없는 토큰은 반드시 실패해야 한다. HP/씨앗/사망/저장 불변 assertion은 유지한다. 고정128 패킷 수신 상한과 달리 backlog를 요청 완료로 오해하지 않는다. 현재62 회귀와 별도 실행이며 [명세](../specs/server-combat-receive-boundary.md)에 실패/한계를 남긴다.

#77 최종 의뢰 사용성 검증은 `tests/run-content-queue-checks.cmd`를 VS x64 환경에서 실행한다. 전체62 회귀 → 관련17 명령 → 클라 Debug/Release이며 로그는 `build/tests/resident-queue-*.log`다. 기존 필터 UI 검사에 누른 중 F/선택 소멸 취소와 각각의 접속 초기화 전제 assertion을 추가했다. [범위와 실행 증거](../specs/quest-usability-boundaries.md). localhost TCP 허용이 필요하며 실제 DB 검사가 아니다.

갱신: 2026-11-18, #65. [구조 입구](README.md).

#65는패킷v6/message120이므로서버·일반클라·stress GUI를함께빌드한다. 전체회귀52개와별도run-chat의SFML문자열history/scroll검사를구분한다. DB없는Windows입력probe의실행절차/IME한계는 [긴채팅명세](../specs/chat-history.md), 현재데이터/렌더/scroll흐름은 [채팅구조](chat.md)를참고한다.

현재 전체 회귀는62개다(#76: 의뢰 필터 규칙 포함). `run-chat.cmd`는 순수채팅규칙과생산클라입력/수신·TCP/프로필배치·다중크기렌더를연결한다. `run-town-walk-quest.cmd`는 순수 의뢰→안내→대화/생산클라 입력·패킷·렌더 검사를 연결한다. 새 실행기는 양수/음수 실패 종료를 모두 거부한다. 별도 `run-field-map.cmd`는생산지도입력/패킷·세션/상태렌더, `run-sprite-frames.cmd`는주민crop/HUD경계를검사한다. [필드 탐험 실행 증거](../specs/field-discovery.md)에서본회귀/별도창검사를구분한다. 옷장 `run-wardrobe.cmd`는 실제 IOCP4worker/게임 DB 대역·메모리 외형 Store와지역채팅경계를검사한다. `run-wardrobe-client.cmd`/`run-wardrobe-ui.cmd`는 생산 client.cpp 기반 wire/렌더·주입 입력 검사다. 실제 DB는 `appearance-db-admin.ps1`(명시 DDL), `appearance-db-check.ps1`/`test-live-wardrobe.ps1`로 구분한다. 승인계정 외 실행하지 않는다. [옷장 명세의 실행 증거](../specs/clubhouse-wardrobe.md)에서 실패/통과/미검증을 확인한다.

`run-approved-load.ps1 -BaselineBeforeWardrobe`는 고정 d426623 서버/v4 도구 산출물로 비교하는 진단 옵션이며 기존 승인계정 재사용을 강제한다. 기본 제품 실행 경로를 바꾸지 않는다. 외형 조회 trace는 opt-in이며 종료 성공이 전체 서버 graceful shutdown을 뜻하지 않는다.

## 개발 환경과 출력

Windows/MSVC x64 개발환경을사용한다. 솔루션을빌드하면아래공식출력경로가생긴다. project직접빌드의project하위x64복사본과혼동하지않는다. SFML2.5.1패키지와Lua헤더/라이브러리는저장소의기존설정을사용한다. 다른기기의VS버전/경로는동일하다고가정하지않는다.

```bat
msbuild TP_2023192003\TP_2023192003.sln /p:Configuration=Release /p:Platform=x64
msbuild TP_2023192003_CLIENT\TP_2023192003_CLIENT.sln /p:Configuration=Release /p:Platform=x64
msbuild stress_test\STRESS_TEST.sln /p:Configuration=Release /p:Platform=x64
```

Debug도Configuration만바꿔빌드한다. 출력은각각`TP_2023192003/x64/Release/TP_2023192003.exe`, `TP_2023192003_CLIENT/x64/Release/TP_2023192003_CLIENT.exe`, `stress_test/x64/Release/STRESS_TEST.exe`다. 일반클라는주변자산루트를찾지만서버는npc.lua등의상대경로가있으므로서버작업폴더를`TP_2023192003/TP_2023192003`로둔다. 서버정상실행은프로젝트DSN/DB가필요하다.

## DB 없는 검사부터

- `tests/run-resident-quest-log.cmd`: 순수3행요약/잠금·생산J/Tab/클릭·읽기불변/수명·3상태×3크기 렌더. 실제DB·OS플레이와 구분한다.

- `tests/run-pashmina-experience.cmd`: 순수3/4조건·독립상태/동시의뢰 안내우선순위, 생산E/F/J/Q·버튼 외부release·잘못된주민/LEAVE·왕복/초기화와 대화12/수첩3/HUD3 렌더. 실제DB/OS 플레이가 아니다. run-content-queue-checks에 포함한다.

- `tests/run-content-queue-checks.cmd`: VS x64 개발환경/저장소 루트에서 전체62회귀 → 관련17명령(resident-quest-filter/resident-quest-map/resident-quest-tracking/resident-quest-log/pashmina-experience/content-boundaries/resident-experience/resident-experience-guidance/field-journal/field-content/chat/town-walk-quest/field-map/sprite-frames/wardrobe-ui/display/travel-client) → 클라Debug/Release2빌드. 로그는 build/tests/resident-queue-*.log. 실제DB 실행기는 호출하지 않는다. `run-content-boundaries.cmd`는 main과 같은 handleGameUiInput을 사용한다. 바깥 PowerShell에서도 LASTEXITCODE를 exit로 전달해 실패 전파를 확인한다.

- `tests/run-resident-experience-guidance.cmd`: 의뢰 목표 우선순위 순수규칙·생산 J목표행/읽기 불변·수첩15/HUD9 렌더. 합성 상태를 주입하며 실제 탐험 플레이로 주장하지 않는다.

- `tests/run-resident-experience.cmd`: 기존 방문 의뢰 후 후속 조사·체험 수락/보고 규칙과 생산 E/F/Q·거점 왕복/수명·4단계×3크기 대화 렌더. 실제 DB나 수동OS 조작이 아니다. 현재 전체 회귀에 순수 의뢰 규칙을 포함한다.

- `tests/run-regressions.cmd`:현재62개 프로그램. 청크/충돌·귀환 규칙/실제worker, 단위·loopback+DB대역·모의TCP부하를 포함한다. 실제DB300명 실행이 아니다.
- `tests/run-field-journal.cmd`: 순수 수첩 요약과 생산 클라 J/행·버튼·읽기 불변/수명/4상태×3크기 렌더. `run-field-content.cmd`는 E/F 조사·체험 입력/취소/렌더와 90% 프로필 경계를 검사한다. [콘텐츠 구조](field-content.md), [수첩 결과](../specs/field-journal.md) 참조.
- `tests/run-field-chunks.cmd`:모든 필드 칸·연결성·제한 캐시·수집 상태·경로 예산과 실제TCP/IOCP4worker+DB대역 이동 검사.
- `tests/run-field-preview.cmd`:가시 청크·타일·캐시 예산, 시작/다리/절벽/끝·충돌 진단과 해상도별 생산 렌더러 출력. 실제 OS 입력/DB 화면/FPS 측정이 아니다.
- `tests/run-travel-client.cmd`:생산클라의 버튼/R키·부분응답·실패/timeout·해상도별 렌더러 출력. 실제 OS 입력/DB 캡처와 구분한다.
- `tests/run-login-screens-preview.cmd`:생산클라파서/커마/loopback·이미지. 일반exe OS입력검증과구분한다.
- `tests/run-region-preview.cmd`:생산맵렌더러/지역·카메라·DBcodec출력. 실제DB조회아님.
- `tests/run-town-preview.cmd`:주민이미지/생산클라입장·보간·퇴장. `run-display.cmd`는화면크기/F11, `run-world-character.cmd`는픽셀스케일/외형검사.
- 서버`--startup-check`:DB/네트워크없이몬스터/맵/주민초기화검사. production실행과같은작업폴더에서실행한다.
- `tools/check-architecture-docs.ps1`: 구조 문서의 UTF-8·상대 링크·입구 규칙 검사다. 함수 설명이 코드와 같은지는 별도 독자/코드 검토가 필요하다.

검사는x64 Native Tools Command Prompt에서workspace루트기준으로실행한다. 산출물은Git무시되는`build/tests`에생긴다. 모의검사에고의실패 RESULT가있어도전체프로그램이그거부를기대하고통과할수있으니마지막종료코드/판정을함께읽는다.

## 실제 DB 부하는 별도 데이터 변경

[run-approved-load.ps1](../../tools/run-approved-load.ps1)은기존GUI와다른제한형콘솔도구를사용한다. 사용자의승인이있을때만실행한다. 실제로그인/이동/종료는캐릭터저장을발생시키며COUNT검사는그저읽기다.

승인된기존범위는900000000~900000299와900001000~900001299,각300개다. 새계정생성조건재현에는새범위승인이필요하다. 기존계정을자동삭제하여빈범위를만들지않는다. `check-load-range.ps1`로전후개수/중복을확인한다.

실행기는localhost3000전용/최대300연결/HoldSeconds2~300(기본15)/로그인45초/drain5초다. outer제한은로그인45+유지+여유15초다. 이미listener가있으면중단하며소유프로세스만정리한다. 서버전체graceful shutdown 검증은아니다. mixed는먼저접속한peer가나머지로그인중에도이동하고,separate는전원로그인후이동한다. 조건을섞어성능개선이라고보고하지않는다.

`analyze-load-trace.ps1`는단계대기·EOF·저장성공반환을요약한다. 성공반환은별도의durable DB readback검증과다르다. `render-load-report.ps1`의PNG는실측도표이지게임캡처가아니다. #10은기존GUI도구를직접검사해야하며새콘솔통과만으로닫지않는다.

## 결과를 남길 위치와 유지보수

기존GUI도구는 [GUI 수명 안내](gui-stress.md)의 별도 실행기 `tools/run-approved-gui-load.ps1 -ConfirmAccountWrites`를 쓴다. 콘솔 실행기와 혼동하지 않는다. 30/100/300 각15초·scene/swap/종료코드·pending수거를 확인하며 실제 DB 저장이 발생한다. GUI의 일괄 close 뒤 서버 송신 오류는 종료 전/후를 구분한다. `tools/render-gui-load-report.ps1`은 실측 도표이며 OS 캡처가 아니다.

실행시점/기준commit/명령/계정범위/성공·실패/미실행은`docs/test-results/`와작업설명에기록한다. 구조설명은이폴더를갱신하고과거실행결과는덮어쓰지않는다. 빌드/회귀와성능부하를동시에돌리지않는다. CP949기존소스수정은인코딩을보존하고새문서는UTF-8로쓴다. 실제게임캡처·생산렌더러테스트출력·설계목업을구분하여미리보기를제공한다.

햇살봉 조명 비교는 `tests/run-field-preview.cmd`가 `build/tests/field-lighting-comparison.png`에 기록한다. 왼쪽은 기존 지형과 캐릭터, 오른쪽은 조명과 그림자가 켜진 생산 렌더러다. [방향광 검증 기준](../specs/field-lighting.md)

## #128 대규모 월드
MSVC x64 개발자 터미널에서 tests\build-mass-world.cmd 후 psutil이 설치된 Windows Python으로 python tests/mass_world_load.py --clients 1000 --rounds 120 실행. 고정 loopback 33092에 격리 서버를 띄우며 tests/mass_world_db.cpp만 링크한다. 실제 DB·일반 서버를 대상으로 하지 않는다. 포트가 점유 중이면 중단한다. 실측 조건과 결과는 [명세](../specs/mass-world.md) 참조. 기존 GUI/실DB 부하 스크립트는 명시한 소규모 생성 조건을 유지한다.
NPC 원본 검사는 기존 초상화 시트를 포함한 22개 SHA256을 검사한다. 일반 서버의 --startup-check 기본값은 200000이다. 서버와 클라이언트를 같이 빌드한다.

## #129 워커 비교와 동시 전투
MSVC x64에서 tests/build-mass-world.cmd를 실행한다. Python 3.12와 psutil을 사용한다. 아래 명령은 각각 127.0.0.1 포트 33092에 서버를 새로 띄우므로 순차 실행한다. tests/mass_world_db.cpp가 DB를 대체한다. 일반 서버에는 시드 고정, 공유 메모리 계측, 워커 비교 옵션이 없다.

~~~powershell
python -B tests/mass_world_load.py --rounds 120 --legacy-workers
python -B tests/mass_world_load.py --rounds 120
python -B tests/mass_world_load.py --combat
~~~

[명세와 결과](../specs/combat-latency.md) · [측정 원본](../test-results/combat-latency-129.json)

## #130 5000명 검증
#129와 같은 격리 빌드와 Python 환경을 사용한다. 재빌드 필수. DB 대역의 GMSEV_LARGE_GRID는 1001~5000명일 때 100×50 구역을 사용한다. 일반 서버와 계정에는 적용되지 않는다. 이동 표본은 5000×120행까지 수용한다. 1000명 이하의 전투는 기존처럼 전원 처치를 요구한다. 대규모 전투는 로그인 중 몬스터가 배회하므로 NoTarget을 명중과 분리하고 다른 유저의 전투 방송을 제외한다.

~~~powershell
python -B tests/mass_world_load.py --clients 5000 --rounds 20
python -B tests/mass_world_load.py --clients 5000 --combat
~~~

[측정 조건과 결과](../specs/load-5000.md)
