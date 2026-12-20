# 클라이언트 화면과 NPC/Lua

## 동적 글자 렌더링 #82

`pixel_text.hpp::PixelText`는 기존 SFML Text API를 유지하되 draw에서 논리 좌표/부모 transform/viewport를 최종 framebuffer 픽셀로 투영한다. 원본 neodgm.ttf의 lowestRecPPEM16을 기준으로16px 배수를 우선하고, 좁은 공간은8~15px 정수 래스터로 맞춘다. 그리는 복사본 scale은1, 잉크 좌표는정수이며 원래 viewport clip과view를복원한다. 원본 문자열은 그대로 두고 극단적장문은그리는복사본만생략한다. `centerText/leftText`는논리컨테이너정보를전달한다. 채팅·프로필90%·로그인/커마/옷장·수첩/지도·귀환/전투·월드이름의 동적텍스트선언은공통타입을사용한다.

주민 이름은 대화 제목·월드 이름·수첩 의뢰 제목에서왼쪽앵커를사용한다(문장/버튼안주민이름까지버튼정렬을바꾸는것은아님). 명목글자크기는기술적양자화로달라질수있고,8~15px fallback/작은창에서16px 원본격자를완벽하게유지한다고주장하지않는다. 원본PNG에박힌문자/OS확대/이미지뷰어재확대는별도다. 새글꼴/원본이미지변경/전체UI리디자인은없다. 사용자UI전담의예외는이번선명도/이름정렬뿐이다. [명세](../specs/pixel-text-rendering.md).

#64: [채팅 구조](chat.md)의 ChatPanel/handleChatInput/drawProfileHud가 기존 ASCII·고정좌표 채팅을 대체한다. #84에서 몬스터 카드 0~5개는 왼쪽 위에 쌓이도록 복원했다. 채팅창의 y는 내 프로필의 P 표시/숨김에 따라 이동한다. 주민prompt/탐험HUD는 오른쪽으로 분리한다. 원본이미지/NPC idle·산책은 변경하지 않는다.

근접주민대화 #61: shared/town_dialogue.hpp는정식ID/type·현재위치·같은Clubhouse·walkable/거리2·중간통로로대상을선택한다. client의townDialogueCandidates는live players의주민3개ID만조회하며정적home좌표로대화하지않는다. town_dialogue_panel.hpp는E/Enter/클릭/닫기·2페이지·idle portrait를담당한다. handleTownDialogueInput이필드지도/옷장/귀환보다앞서대화중입력을소비하고상호모달을차단한다. drawTownDialogueUi/input마다LEAVE·범위이탈을정리하고moveAvatar/끊김/새로그인에서도닫는다. 서버NPC산책/수면은계속되며로컬안내대사는LLM/Lua생성이나서버대화권위가아니다.

접속 중 탐험 #60: `field_discovery.hpp::Record`는 active+5비트 상태만 가지며 서버확정 본인 AVATAR_INFO/ENTER/MOVE 처리 뒤 observe한다. AVATAR_INFO가 세션기록을활성화하고 중복정보는기록을지우지않는다. 단순moveAvatar/키입력·타플레이어이동에서는기록하지않는다. 유효SunnyPeak walkable타일·지점Chebyshev거리2이내를방문으로본다. 거점전환은유지,gameConnectionLost/beginLoginConnection은reset. 지도는같은Record의count/visited를표시하며서버·DB·패킷·보상은변경하지않는다. 메모리기록의한계를화면에명시한다.

필드 지도 #59: `field_map_panel.hpp`와 `handleFieldMapInput`은 옷장/귀환/채팅/이동 입력보다 먼저 처리한다. 열려 있으면 게임 입력을 소비하며 네트워크 수신/월드 갱신은 계속된다(서버 일시정지 아님). disconnect/새 로그인/거점 전환에서 닫는다. M/클릭은 위치를 보내지 않는다. 북서부 상세 지도와 [전체 지도](mass-map.md)를 범위 변경 시 생성하고 현재 위치/5개공통ID/거점출구만 매 프레임 표시한다. 지도용 작은 texture는 넓은 월드 렌더 texture와 별개다. 기존 글꼴·패널·letterbox 좌표를 유지한다.

갱신: 2026-11-17, #57. [구조 입구](README.md).

주민 원본 rect는 town_npc_renderer.hpp의 명시 셀을 사용한다. Boss 정면 수염/귀, Pashmina 정면/뒤, Snoozer 수면 프레임 잘림을 수정했고 `tests/run-sprite-frames.cmd`가24경우의 셀 픽셀 완전성과 인접 프레임 혼입0을 검사한다. 원본PNG·idle/산책·2배·발기준은 그대로다. 플레이어8프레임/90외형은 기존 원본일치 검사로 유지한다. 훈스터는50×50 단일원본 전체를 쓰고52×52의 텍스처 밖 참조를 제거했다.

프로필 nameText는 `profile_layout.hpp::placeName`으로 NAME/SEED 사이 전용 nameSlot에 glyph bounds를 맞춘다. 전체 이름 데이터는 보존하며 화면 배치만 축소·중앙 정렬한다. 이전 문서의 SPEED 겹침은 실제 raster의 SEED 라벨 겹침을 잘못 부른 것이므로 [#57 명세](../specs/sprite-frame-integrity.md)에서 정정한다.

## 일반 클라이언트

[client.cpp](../../TP_2023192003_CLIENT/client_sample/client.cpp)의 main이 SFML 창·입력·로그인 단계·게임 화면을 운영한다. SFML TcpSocket의 논블로킹 송수신을 사용하며 서버와 달리 IOCP를 사용하지 않는다.

- beginLoginConnection/pumpLogin: 제한시간안에로그인요청을부분송신하고응답을누적수신한다. 실패하면커마로복귀하여선택을유지한재시도를지원한다.
- process_data: TCP바이트를길이별로조립하고is_valid_server_packet으로v6길이/지역/위치/외형을검증한다. [옷장 흐름](wardrobe.md)은 독립 draft·서버 확정 통지·실패 처리를 담당한다.
- ProcessPacket: 본인초기정보/이동,객체ENTER/LEAVE,지도,전투/채팅응답을화면상태에반영한다. 클라는전투결과의최종판정자가아니다.
- OBJECT.position은region/local단일원본. moveAvatar가본인지역변경때players/map/combat/near목록을지운다. 다른지역타인의ENTER/MOVE/MAP은적용하지않는다. 같은local좌표의다른지역도구별된다.
- client_main: 지역 배경·필드 아이템 → 발 위치 Y 오름차순으로 정렬한 플레이어·주민·몬스터 → 전투 표시·라벨·HUD. 주민 산책 보간은 정렬과 렌더에서 같은 프레임 시간을 사용하고, 같은 Y는 ID로 순서를 고정한다. [clubhouse_renderer.hpp](../../TP_2023192003_CLIENT/client_sample/clubhouse_renderer.hpp)의 legacy overload는 기존 진단 테스트 전용이다. [#102 명세](../specs/actor-depth-order.md).

[login_flow.hpp](../../TP_2023192003_CLIENT/client_sample/login_flow.hpp)는start/Customize/Connecting/Game단계전이를제한한다. [window_display.hpp](../../TP_2023192003_CLIENT/client_sample/window_display.hpp)는논리화면비율/입력좌표변환/F11전체화면·창복원에관여한다. 초광폭에서시야를더넓히는기능과단순크기맞춤은다르다.

[client_asset_paths.hpp](../../TP_2023192003_CLIENT/client_sample/client_asset_paths.hpp)가실행파일주변의자산루트를탐색한다. [hamster_customizer.hpp](../../TP_2023192003_CLIENT/client_sample/hamster_customizer.hpp)는외형선택/텍스처, [world_character.hpp](../../TP_2023192003_CLIENT/client_sample/world_character.hpp)는월드원본픽셀스케일·발기준배치를담당한다. 커마미리보기크기와월드캐릭터크기는별도다.

## NPC의 판단과 실제 행동

NPC 전체 행동을 Lua가 독자적으로 실행하는 구조는 아니다.

```text
Lua choose_direction → C++ 충돌/지역검사 → 위치반영 → 시야/패킷
타이머 만료 → IOCP에 행동 게시 → worker가 generation/대상검사 → 실행
```

[npc_script.hpp](../../TP_2023192003/TP_2023192003/npc_script.hpp)는 VM 생성·바인딩, 예산 제한 호출, 오류 격리를 담당한다. [npc.lua](../../TP_2023192003/TP_2023192003/npc.lua)는 개별 NPC의 방향 선택과 동일 칸 플레이어 인사 정책이다. C++가 이동·충돌·A*·전투·타이머·네트워크 권위를 소유한다. script 오류·예산 초과는 해당 NPC의 script 비활성화로 격리하여 서버 전체를 멈추지 않도록 한다.

API_get_x/API_get_y는 이제 지역 내부 좌표다. 같다는 이유로 지역까지 같은 것은 아니다. C++의 지역 검사와 메시지 대상 검사를 우회해 다른 지역에 알림을 보내면 안 된다. Lua 인수 검증을 RAII 잠금보다 먼저 하여 Lua 오류가 잠금을 남기지 않게 한다.

## 주민·적·부활

#97: 로컬 캐릭터 종류로 리본 HUD 초상화를 고르고, 주민 대화창은 주민 타입으로 개별 초상화를 고른다. 누락 시 기존 배경/주민 스프라이트를 사용한다. 써니 피크 세 번째 기존 스폰은 훈스터(타입 2)이며 기존 몬스터 산책·추격·리스폰 경로를 사용한다. [검증](../specs/profile-portraits-hunster.md).

#95: 클럽하우스 Boss와 Pashmina는 관찰자가 있는 기존 2~4초 행동 차례에만 별도 `town_residents.lua`로 걷기/쉬기를 고른다. C++은 난수·방향·벽/점유/집 주변 범위·위치 전송을 계속 담당한다. Snoozer는 호출하지 않는다. 서버 시작 시 작업 폴더에서 스크립트를 한 번 읽고, 누락·잘못된 값·오류·명령 예산 초과 시 기존 C++ 선택으로 복귀한다. 실행 중 재로딩은 없다. [검증 명세](../specs/town-resident-lua.md).

[town_npcs.hpp](../../shared/town_npcs.hpp)는주민종류/배치, [town_behaviour.hpp](../../shared/town_behaviour.hpp)는안전산책/대기정책이다. myserver.cpp의serviceTownResidents가관찰자/점유/허용영역을확인하고움직임과시야변경을보낸다. 잠자는주민은성격에맞는고정대기동작이며적처럼공격하지않는다.

클라의 [town_motion.hpp](../../TP_2023192003_CLIENT/client_sample/town_motion.hpp)는산책보간/방향, [town_npc_renderer.hpp](../../TP_2023192003_CLIENT/client_sample/town_npc_renderer.hpp)는스프라이트프레임/idle렌더를담당한다. 서버의자율행동과클라의시각보간은다른역할이다.

적은wakeUpMonster/trySleepMonster/doMonsterRandomMoving와OP_MONSTER_CHASE경로를사용한다. [monster_lifecycle.hpp](../../TP_2023192003/TP_2023192003/monster_lifecycle.hpp)는사망/respawn시각/generation무효화와원본spawn자료→Position복원을담당한다. doTimer의world tick에서serviceRespawns가씨앗복구/주민/몬스터부활을처리한다. generation은죽기전/이전추격이벤트가새상태에적용되지않게하는표식이다.

위치 없는 채팅·전투 메시지에 지역 전환 세대 태그를 모두 넣은 상태는 아니다. 이는 NPC의 행동 generation과 별개인 후속 개념이다. 개인 집·새 NPC·새 AI 정책·추가 지역은 별도 명세로 추가한다.

## #53 거점 이동 UI

handleTravelInput → ClientState.begin → send_packet/PacketOutbox → 서버 MOVE/결과 순서다. travel_panel.hpp가 버튼/대기/오류를 표시한다. 키 반복·채팅·timeout·종료·캐시 정리는 [귀환 구조](travel.md)에 정리했다. 주민 idle/산책 정책이나 스프라이트는 변경하지 않았다.

## #54 가시 필드·화면 밖 제외

ClubhouseRenderer의 FieldRenderer는 shared 청크 지형을 읽어 가시 타일만 그린다. client_main의 플레이어/NPC draw는 같은 지역과 한 칸 여유의 화면 범위를 통과해야 한다. 카메라는 Position의 지역 크기로 끝을 clamp한다. [청크 구조와 예산](field-chunks.md)을 참조한다. 기존 NPC idle/산책은 유지하며 새 대량 NPC를 추가한 것은 아니다.

## #66–68 필드 콘텐츠

생산 입력은 수첩 J → 주민 대화 → 필드 조사 E/F → 지도/옷장/귀환/채팅 순으로 소비한다. 수첩과 조사는 서로 배타적이며 서버 월드/NPC idle은 계속 갱신한다. [필드 콘텐츠](field-content.md)에 근접 판정·취소·접속 수명·읽기 전용 수첩 및 프로필90%/채팅 stack 경계를 정리했다. 새 NPC나 Lua 정책/서버 권위를 추가한 작업은 아니다.

## #90 도트 커마 화면

HamsterCustomizer::load는 기존90조합·world atlas 외에 비선택 표시용 회색/65%알파90텍스처와 원본 Map 장식 텍스처를 한 번 캐시한다. 실제 외형 데이터/로그인 패킷/DB는 동일하다. draw는 clock 시간을 drawAt에 전달하며 선택 캐릭터만 조명·컬러·진한 그림자를 표시한다. 비선택도 독립 위상의 2px idle/짧은 눈 감기를 유지한다. 추가 요청으로 캐릭터는2.5배 nearest 표시이며 발밑/좌우 기준선을 공유한다.

customization_layout.hpp가 탭/캐릭터/색 원/옵션/화살표/하단 버튼의 draw와 hit 좌표를 소유한다. 색은 원형 hit, 눈/액세서리 행 화살표는 기존3값 순환, 기존 방향키/F1–F5도 유지한다. customizer_view.inl은 계단형 원/캡슐·선택 행·원본 장식과 두 실제 스프라이트를 그린다. 상단 두 얼굴은 알파 조사로(234,240,41,21)를 사용하고 네 변 투명 여백 검사로 잘림을 막는다. drawAt 시간 인수는 고정 시점 회귀용이고 게임은 실제 clock을 쓴다. [명세/방향/검증](../specs/pixel-customizer-home.md).

접속 실패 후 같은 커마로 돌아오면 status 슬롯(110,652,680,28)에 진한색 안내를 그려 옵션/버튼과 겹치지 않는다. 편집/연결 전환과 패킷은 기존 LoginFlow를 그대로 사용한다. 테스트 캡처는 RenderTexture 컨텍스트 상태를 초기화하고 판넬 픽셀 존재를 확인하여 잘못된 검은 배경을 유효 화면으로 취급하지 않는다.

## #85 커마 한글과 원본 지역명·프로필

#89 최종 정리: npcNameArea는 실제 프레임 bounds 중심을 슬롯 중심으로 잡으며 주민/적의 머리 위 이름은 centerText를 사용한다. 본인·적 프로필 값 왼쪽 정렬은 바꾸지 않는다. 지도/수첩 메뉴는 새 제공 지도.png/찾기.png 원본을 쓴다. 시스템 UI 안내에서 중점 문자를 제거하며 사용자 입력은 필터링하지 않는다. [최종 명세](../specs/portfolio-ui-final.md)와 [성능 우선 큐](../work-backlog.md)를 참조한다.

#88 HUD 메뉴: hud_menu_icons.hpp의 캐시는 제공 원본3장을 한 번 읽고 알파16초과 경계+2px를 기록한다. draw는 같은 crop/비율/nearest를 사용해 사각형 배경 없이 그리며 짧은 한글·단축키만 표시한다. FieldMapPanel/WardrobePanel/FieldJournalPanel의 entry와 draw는 같은 hud_menu::entry를 참조한다. 지도/옷장 slot은 (752,124,128,108), 수첩은 (752,246,128,108)이다. 기존 지역 조건/모달 입력 차단은 유지하고 다른 모달 위에 커진 진입 아이콘을 다시 그리지 않는다. 가방 아이콘은 탐험 수첩이지 신규 아이템 인벤토리가 아니다. [명세](../specs/image-hud-menu.md).

#103 모달 닫기: 지도·수첩/의뢰·조사·대화·옷장·로그인 커마는 `hud_menu::Icons::drawClose`에 각 패널의 마우스 입력 슬롯을 그대로 넘긴다. 동일한 알파 크롭을 쓰고 글자·사각 배경은 그리지 않는다. 지도 표식과 기존 닫기 키는 유지한다. [명세](../specs/shared-close-icon.md).

#104 주민 대화는 가장 가까운 유효 주민의 보간 좌표와 애니메이션 프레임에 머리 위 프롬프트를 놓는다. 그 슬롯의 클릭이나 Space/E로 열고, 필드의 Space 공격 입력은 유지한다. [명세](../specs/resident-head-prompt.md).

#105 필드 씨앗은 `seed.png`를 사용한다. 월드 몬스터와 로컬 캐릭터는 발을 기준으로 스케일하며, 로컬 idle은 마지막 좌표 이동 기준으로 키를 조금씩 바꾼다. 주민 대화는 우하단 카드의 클릭 슬롯을 사용한다. [명세](../specs/field-visual-dialogue.md).

#87 보정: 본인 값은 valueTextSize32와 높이32 슬롯을 사용하며 왼쪽 정렬한다. 라벨과 값 사이 간격도 확보한다. 적 카드는300×70/행간76으로 소폭 확대하고 값은20px 요청/왼쪽 정렬로 원본 라벨 비율에 맞춘다. 긴 값은 PixelText 영역 fit을 유지한다. 채팅 기본 숨김과 입력 경계는 [채팅 구조](chat.md) 및 [명세](../specs/chat-hidden-profile-type.md)에 연결한다.

#86 보정: 지역명 원본을 사용자 제공 투명 버전으로 갱신하고 Sunny Peak는 sunny-name.png의 (0,4,80,18), Clubhouse는 (196,216,80,18) 테두리 전체를 사용한다. Sunny Peak 상단4행의 다른 글자 잔여 픽셀은 제외한다. 커마 액션은 customization_layout::button의 공통 사각형(y494/h40)을 draw와 클릭 양쪽이 참조한다. 글자는 buttonTextSize18로 통일해 짧은/긴 버튼의 래스터 크기 분기를 방지한다. 2px 테두리와 패널 안 하단 배치 외 기존 색/입력/DB 경로는 유지한다. [#86 명세](../specs/transparent-region-buttons.md).

HamsterCustomizer는 한글 선택명/제목만 표시하며 계정·닉네임 줄과 하단 키 안내를 그리지 않는다. 입력 경로는 기존 그대로다. 접속 상태는 UTF-8 문자열로 저장하고 fromUtf8로 표시한다. ClubhouseRenderer::load는 assets/maps/region-names-source.png를 읽어 drawLabel에서 원본 Clubhouse/Sunny Peak 이름만 정수3배로 표시한다. 기존 제목 패널과 발판 설명은 제거했다. 지역 이동 판정은 변경하지 않았다.

profileFontInit는 avatar의 실제 이름/씨앗/레벨/체력/경험치를 매번 profile_layout의5슬롯에 같은18px 요청 크기로 가운데 정렬한다. HP는 한 문자열로 구성한다. 기존 maxHpText 객체는 경험치 표시용으로 재사용하며 별도의 최대 체력 텍스트를 그리지 않는다. 원본 영문 라벨은 제공 리소스 그대로 유지한다. 자세한 범위/실행은 [#85 명세](../specs/korean-ui-profile.md).

## #83 좌표 표시와 NPC 이름 앵커

client_main의 왼쪽 위 디버그 좌표 문자열 생성·draw만 제거했다. 게임 위치와 지도 안의 좌표 표시는 유지한다. ui_alignment::npcNameArea는 현재 sprite.getGlobalBounds()의 left, top-24에 폭160 이상·높이20의 이름 슬롯을 만든다. town_npc_renderer의 주민과 client.cpp의 비플레이어 이름은 이 슬롯에 leftText로 정렬한다. 프레임 크기·반전·스케일이 반영된 실제 머리 위를 따라가며 플레이어 이름 경로는 바꾸지 않았다. [명세와 실행 증거](../specs/portfolio-screen-cleanup.md)를 참조한다.

## 몬스터 처치 경험치 #118

클라이언트 `ProcessPacket`은 로그인 `S2C_P_AVATAR_INFO`와 전투·채집의 `S2C_P_STAT_CHANGE`에서 확정된 레벨과 EXP를 받는다. `drawProfileHud`는 매 프레임 기존 LEVEL/EXP 슬롯에 값을 표시한다. 서버 진행도는 [처치 보상 명세](../specs/monster-progression.md)에 정리했다.

## 몬스터 피격 도트 #119

`ProcessPacket`이 서버 피격 패킷에서 실제 HP 감소를 확인하면 몬스터의 타일 위치에서 도트 효과를 시작한다. `CombatHud`의 최대 24개 기록은 월드 좌표와 시작 시간을 담고, 0.24초 동안 다섯 도트의 위치·크기·투명도로 계산한다. 카메라를 뺀 뒤 캐릭터 위에 그린다. 사망 처리로 몬스터 HUD가 지워져도 이미 시작한 효과는 끝까지 재생되며, 지역 변경 초기화에는 함께 지워진다. [피격 명세](../specs/monster-pixel-hit.md)

#120은 실제 스프라이트의 위쪽 경계를 도트 원점으로 사용해 머리 위 양옆에 타격을 표시한다. 연속 공격에 겹치던 화면 전체 ATTACK 배너를 제거했다. [피격·사냥 검증](../specs/monster-pixel-hit.md)

## 몬스터 대기 포즈 #121

햇살봉의 HAM과 HUN은 각자의 원본 프레임을 발 위치 기준으로 배치한다. `world_character::monsterIdleCompression`은 마지막 실제 이동 후 시간을 받고 조금씩 다른 위상과 속도로 0~3 또는 0~2픽셀의 세로 변화를 계산한다. `OBJECT::monsterSprite`가 같은 포즈를 몸체, 투영 그림자, 물 반사 및 머리 위 피격 기준에 제공한다. [대기 동작 명세](../specs/monster-idle-breathing.md)

## 월드 캐릭터 조명 #122

[캐릭터 조명 명세](../specs/world-actor-lighting.md). `ClubhouseRenderer::prepareActorLight`는 배경 합성 뒤 동일 셰이더를 캐릭터 모드로 설정한다. 햇살봉 캐릭터 본체의 색에는 바닥 조명의 52%를 섞고, 클럽하우스는 이동하는 구름 없이 일정한 실내 색을 곱한다. `OBJECT::draw`와 `TownNpcRenderer::draw`가 스프라이트에만 셰이더를 전달한다. 픽셀 알파, 이름표, 체력 UI, 기존 그림자와 물 반사는 각자의 합성 규칙을 따른다.

## 홈과 실내 및 커스터마이징 조명 #123

[화면 조명 명세](../specs/cozy-screen-lighting.md). 공통 `TerrainLight`의 Home 모드는 원본 제목 이미지와 커마의 흐린 배경에 따뜻한 색을 입힌다. IndoorTerrain 모드는 클럽하우스 배경에 일정한 실내 조명을 합성한다. 커마의 선택 캐릭터는 IndoorActor 모드를 공유하며 팔레트와 옵션 이미지는 원래 색으로 그린다. 로그인/로딩/커마는 공통 배경 경로를 사용하며 스프라이트 조명 실패는 기존 그리기 경로로 이어진다.
