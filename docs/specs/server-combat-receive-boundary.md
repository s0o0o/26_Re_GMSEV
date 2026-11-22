# 동시 공격 회귀 수신 경계 #78

2026-11-22 / 사전 명세 / 구현 중 / 기준 main70af95b.

목적: 4worker·4peer 이동/동시 공격 fixture의128패킷 상한 실패 원인을 제품 응답 누락과 fixture backlog로 구분한다. 상한/timeout 확대만으로 통과시키지 않는다.

범위: 기존 DB 대역 실제 IOCP worker 테스트, 수신 패킷 계측·요청 완료 경계와 결정적 회귀. 제품/패킷 변경은 원인 증거가 필요하며 발견 시 이슈/명세를 먼저 갱신한다. 실DB/계정/부하 권한 확대 없음.

- AC-01: 기존 조건을 반복 실행하고 실패/성공·패킷 종류/개수를 기록한다.
- AC-02: 고정128 상한 실패를 결정적 backlog 조건으로 재현하고, 요청 처리 뒤 경계를 확인하는 수정은 누락/오류를 계속 실패로 판단한다. 단순 상한 확대 금지.
- AC-03: HP5→0·씨앗 총35·사망1회·각 peer 동일 전투순서·종료/저장 검증 유지. 수정 후 반복/관련회귀 및 서버 Debug·Release 빌드.
- AC-04: 현재 구조/AI 기록·재현 미리보기(실측 도표 또는 관련 fixture임을 표시)·이슈/main 반영/안전정리. 모든 실제DB/장기 안정성 해결로 확대하지 않는다.

열린 질문: 늦게 온 이동/지도 응답이128 상한을 채우는지, 응답과 요청 간 token 없는 공격검사의 stale 응답 소비가 있는지 실제 계측한다.

## 2026-11-22 실행 결과 / 검증 완료

- AC-01: 기존 binary 8회 모두 통과(자연 실패 재발 아님). 결정적 MOVE160 주입으로 수정 전 `exhausted=128 type2=128`, assertion/exit -1073740791 재현. 과거 한 번의 실패와 동일 기전인지는 원본 packet trace가 없어 확정하지 않는다.
- AC-02: fixture에 ATTACK→우/좌 MOVE의 고유 토큰 fence를 추가. receive/readExactBefore는 고정 패킷 수 대신3초 absolute deadline/select를 사용한다. 제품/프로토콜 변경 없음. 수정 후 같은160 주입10회 PASS, 관측 최대 MOVE302개 후 올바른 token 확인. 보내지 않은 token negative oracle은 completed=0/assertion으로 거부되었고 runner는 그 특정 실패만 기대한다.
- AC-03: 같은 HP5→0/씨앗35/동일 전투순서/사망1/저장·수거 assertion 유지. run-server-combat-boundary + run-server-world + 서버 Debug/Release 실행, 바깥 VERIFY_EXIT=0. 공유 receive의 다른 모드/전체62는 다음 실행기 단계에서 재검증한다.
- AC-04: 실측 로그 기반 combat-boundary-report.png 직접 열람. 게임 캡처가 아닌 DB 대역 테스트 도표다. 구조14문서149링크/diffcheck 통과. 최초 수정 compile은 Windows max 매크로 충돌로 실패하여 `(Clock::time_point::max)()`로 해결한 뒤 실제 재실행했다. 기존 LNK4098 등 경고 유지. real DB/300명·장기부하/과거 크래시 원인 확정은 제외한다.

커밋·원격 포함/안전정리·종료는 #78 최종 댓글에 연결한다.
