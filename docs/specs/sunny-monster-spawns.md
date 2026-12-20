# #127 햇살봉 몬스터 분산
구현 중 · 기준 79a71d2. 출구에만 있는 3개 지점을 유지하고 기존 두 유형을 전역에 분산한다. UI, 저장 형식, AI, 전투 및 환경변수 상한은 유지한다.
- AC-01 shared/field_content.hpp → respawn_test. 5개 명소 주변과 시작 구역 밖 16타일 구획마다 생성한다. 중복, 물, 절벽, 통로, 표지판은 피한다.
- AC-02 monster_lifecycle → respawn_test. 처치 후 기존 30초 경계와 원위치 복귀를 전 지점에서 확인한다.
- AC-03 Release 서버 시작 수와 원거리 클라이언트 표시를 확인한다. 실제 계정 대신 격리 TCP로 촬영한다.

## 검증 완료 2026-12-20
Windows x64 기준 79a71d2 + #127. AC-01/02 MSVC C++17 respawn_test 최초 귀환 통로 실패 → x=10 후보 이동 후 respawn_test, clubhouse_map_test 실행 통과. AC-03 서버 Release 및 --startup-check 265 확인. DB 대역 TCP 촬영에서 꽃길·절벽·동쪽 초원 몬스터 표시 확인. 실제 DB 서버 265 시작 및 일반 클라 1개 재실행. 시작 로그 상수는 별도 출력 빌드에서 수정 확인. 전체 회귀 및 대규모 부하는 미실행.
