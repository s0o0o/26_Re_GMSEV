# #131 격리 GUI 분산 테스트
- AC1 tests/isolated_gui_server_db.cpp에서 GMSEV_GUI_FIELD=1일 때 계정별 의사난수로 Sunny Peak 보행 타일을 선택한다. 기본은 거점이며 실DB, 서버, 렌더러는 유지한다.
- AC2 tests/build-isolated-gui-load.cmd로 빌드하고 루프백에서 몬스터 20만, 접속 목표 1만으로 실행한다. 실제 GUI 캡처와 로그를 대조하고 목표 달성 여부를 별도 기록한다.
- AC3 첫 실행에서 전체 필드가 잘려 격리 분산 모드에 한해 DrawModule의 투영 배율을 맞춘다. 서버 응답 좌표와 지연, 접속 수 표시는 유지한다.

## 실행 결과
- AC1·AC3 빌드 성공(LNK4098 경고). 필드 모드에서 전체 영역에 점 분산 확인. 기본 거점 모드는 코드 확인만 수행.
- AC2 로컬 TCP 및 모의 DB, 몬스터 200,000. 제한 시간 내 4,881회 시도, 로그인 4,580명, 이동 응답 4,579명, 오류 97건. GUI_PEAK과 gui-peak.bmp 모두 4,580명, 표시 Delay 3,418ms. pending=0 drained=1. 캡처 검증 완료, 1만 부하 목표는 passed=0. 서버 정원 판정에는 사용할 수 없다.
