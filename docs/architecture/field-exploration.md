# 필드 장식·지도·접속 중 탐험

주민안내 #62: `exploration_guidance.hpp::State`가접속중Record에서첫미방문ID를선택한다. E대화의G/버튼요청은현재대상의근접유효성·모달차단을통과해야한다. 방문관찰뒤update로다음미방문목표/전체완료를계산하고거점왕복은유지한다. disconnect/새로그인에서는Record와함께reset한다. 지도는목표ID의외곽선·범례글자를그리며`exploration_guidance_hud.hpp`는필드의방향/Manhattan좌표거리또는거점R안내를표시한다. 최단경로/우회거리라고부르지않으며NPC근접prompt/열린모달/채팅중에는HUD를숨겨겹침을막는다. 안내는고정규칙/로컬문구이며새서버패킷이나LLM요청을실행하지않는다.

2026-11-17 · #58/#59/#60 · [구조 입구](README.md), [3단계 큐](../specs/field-exploration-queue.md).

## 자료의 단일 원본

- [field_terrain.hpp](../../shared/field_terrain.hpp): 기존 실제 지형·충돌. 이번3단계에서 변경하지 않았다.
- [field_landmarks.hpp](../../shared/field_landmarks.hpp):5개 고정ID·지역내좌표·이름, 결정적 grass 장식. 서버 게임 상태나DB 테이블이 아니다.
- [field_renderer.hpp](../../TP_2023192003_CLIENT/client_sample/field_renderer.hpp): 기존 atlas의꽃/잔디·구역색조·가시표식/그루터기. 장식은충돌을추가하지않는다. DrawStats chunks≤6/tiles≤288/details≤288/landmarks≤5,LRU12.
- [field_map_panel.hpp](../../TP_2023192003_CLIENT/client_sample/field_map_panel.hpp): 북서부 256×256 상세 지도와 2000×2000 전체 지도를 [위치에 따라 전환](mass-map.md)하고 현재위치/거점출구/동일5개표식과범례를표시. 월드전체텍스처를매프레임만드는것이아니다.
- [field_discovery.hpp](../../shared/field_discovery.hpp):접속활성+5비트방문상태. 현재위치가유효SunnyPeak/walkable/표식거리2이내일때만비트를추가한다. 방문은경제/보상/영속저장과무관하다.

## 처리 흐름

생산 client.cpp의검증된본인 AVATAR_INFO → Record.start → moveAvatar → Record.observe 순서다. 이후 본인 ENTER/MOVE에서만 observe한다. 타플레이어이동·클라키입력·단순moveAvatar 호출은기록하지않는다. 중복AVATAR_INFO는같은접속기록을보존한다.

키/마우스 → handleFieldMapInput → 열린지도면소비 → 닫힌경우옷장/귀환/채팅/이동으로진행한다. 지도열림은게임일시정지가아니라입력보호다. 서버수신/NPC/월드갱신은계속된다. M반복은release가있기전재토글하지않으며기존전역F11처리는유지한다. 지도클릭은텔레포트가아니다.

거점이동:지도닫기/기록유지. gameConnectionLost 또는 beginLoginConnection:지도/Record초기화. 로그인한저장위치가표식주변이면새접속의첫방문으로기록할수있다. 지도범례와진행수는같은Record를읽고상태글자/색을함께표시한다. ‘접속 중 기록 / 재접속 시 초기화’ 문구는실제수명계약이다.

## 검증·한계

`tests/run-field-landmarks.cmd`는62640도달·5개고유ID·grass장식조건, `tests/run-field-map.cmd`는생산입력/패킷/세션정리와렌더를검사한다. `field_discovery_test.cpp`는거리/막힘/중복/5비트상한·초기화를검사하며전체회귀에포함한다. 지도/상태PNG는생산렌더러검사이며수동OS/실제DB·부하검사가아니다. 현재최종실행결과와한계는 [탐험 명세](../specs/field-discovery.md)에날짜별로남긴다. #41/#10잔여를이UI작업으로해결했다고보지않는다.
