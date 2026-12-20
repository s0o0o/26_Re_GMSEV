#include <iostream>
#include <array>
#include <WS2tcpip.h>
#include <MSWSock.h>
#include <thread>
#include <vector>
#include <mutex>
#include <unordered_set>
#include <concurrent_priority_queue.h>
#include <queue>
#include <chrono>
#include <cmath>
#include <algorithm>

#include "..\..\shared\protocol.hpp"
#include "server_config.hpp"
#include "startup_config.hpp"
#include "../../shared/clubhouse_map.hpp"
#include "../../shared/field_content.hpp"
#include <cstring>
#include "world_map.hpp"
#include "../../shared/player_progression.hpp"
#include "pathfinder.hpp"
#include "../../shared/login_input.hpp"
#include "game_session.hpp"
#ifdef GMSEV_MASS_METRICS
#include "../../tests/mass_probe.hpp"
#endif
#include "monster_lifecycle.hpp"
#include "world_events.hpp"
#include "session_completion.hpp"
#include "npc_script.hpp"
#include <fstream>
#include <iterator>
#include <deque>
#include "town_resident_script.hpp"
#include "region_sector_index.hpp"
#include "../../shared/town_npcs.hpp"

using namespace std;

#include "include/lua.hpp"
#include "session_registry.hpp"

#include "game_database.hpp"
#include <locale.h>

#pragma comment(lib, "WS2_32.lib")
#pragma comment(lib, "MSWSock.lib")
#pragma comment(lib, "lua54.lib")

// 전역변수들 ========================================================

HANDLE g_hiocp;
SOCKET gServerSocket, gCliSocket;

// SESSION 부분 ============================================================

OVER_EXP gOverExp;

//////////////////////////////// a*알고리즘 

// ============================================================

bool isPlayer(int sessionId) {
	return sessionId < MAX_USER;
}

bool isMonster(int sessionId) {
	return !isPlayer(sessionId);
}

bool isCanSee(int from, int to)
{
    WorldStateLock stateLock;
	auto from_it = clients.get(from);
	std::shared_ptr<GAMESESSION> fromUser = from_it;

	auto to_it = clients.get(to);
	std::shared_ptr<GAMESESSION> toUser = to_it;
    if(!fromUser || !toUser) return false;
    if(!world_regions::same(fromUser->object.location(),toUser->object.location())) return false;

	if (abs(fromUser->object.position.x - toUser->object.position.x) > VIEW_RANGE)
		return false;
	return abs(fromUser->object.position.y - toUser->object.position.y) <= VIEW_RANGE;
}

bool isMonSee(int from, int to)
{
    WorldStateLock stateLock;
	auto from_it = clients.get(from);
	std::shared_ptr<GAMESESSION> fromUser = from_it;

	auto to_it = clients.get(to);
	std::shared_ptr<GAMESESSION> toUser = to_it;
    if(!fromUser || !toUser) return false;
    if(!world_regions::same(fromUser->object.location(),toUser->object.location())) return false;

	if (abs(fromUser->object.position.x - toUser->object.position.x) > 5)
		return false;
	return abs(fromUser->object.position.y - toUser->object.position.y) <= 5;
}


void initializeMap() {
    std::cout << "[MAP] Clubhouse 24x18 + Sunny Peak " << world_regions::fieldWidth << "x" << world_regions::fieldHeight << " (lazy 16x16 terrain chunks)" << std::endl;
    initializeFieldMap();
    std::cout << "[MAP] Two regions ready." << std::endl;
}

// timer ===============================================================
enum EVENT_TYPE { EV_RANDOM_MOVE, EV_RUN, EV_CHASE };	// EV_RUN -> 이게 NPC가 3칸이동하게하는 

struct TIMER_EVENT {
	int obj_id;				// 이 타이머 이벤트 수행할 객체ID(player또는 npc)
	chrono::steady_clock::time_point wakeup_time;	// 이벤트 실행되는 시간
	EVENT_TYPE event_id;		// 이 이벤트 종류
	int target_id;				// 이벤트 대상 id

    std::uint64_t generation=0;
	constexpr bool operator < (const TIMER_EVENT& L) const
	{
		return (wakeup_time > L.wakeup_time);
	}
};

std::priority_queue<TIMER_EVENT> timerQueues[TIMER_THREAD_COUNT];
std::mutex timerLocks[TIMER_THREAD_COUNT];

int get_timer_queue_index(int id) {
	return id % TIMER_THREAD_COUNT;
}

// Region-local, independently keyed sparse sectors. Legacy coordinates are adapted at location().
region_sectors::Index worldSectors(SECTOR_SIZE);

void GAMESESSION::updateSector(short,short) {
    WorldStateLock lock;
    worldSectors.put(object._id,object.location());
}

std::unordered_set<int> GAMESESSION::getNearBySessions() {
    WorldStateLock lock;
    std::unordered_set<int> result;
    const auto location=object.location();
    for(int id : worldSectors.nearby(location,VIEW_RANGE,object._id>=MAX_USER ? MAX_USER : -1)) {
        if(id==object._id) continue;
        auto other=clients.get(id);
        if(!other || other->_state!=ST_INGAME || other->disconnectStarted || other->transportFailed || other->monster._isDie) continue;
        if(world_regions::inRange(location,other->object.location(),VIEW_RANGE)) result.insert(id);
    }
    return result;
}

// NPC + lua =============================================================

void addPickupViewers(world_regions::Position pickup,std::unordered_set<int>& viewers,int skip=-1) {
    // Near-monster visibility is smaller than the actual map packet rectangle.
    for(int id : worldSectors.nearby(pickup,SCREEN_WIDTH-1)) {
        if(id==skip || !isPlayer(id)) continue;
        const auto viewer=clients.get(id);
        if(!viewer || viewer->_state!=ST_INGAME || viewer->disconnectStarted || viewer->transportFailed) continue;
        const auto position=viewer->object.location();
        const int left=world_layout::cameraX(position),top=world_layout::cameraY(position);
        if(field_chunks::onScreen(pickup,position.region,left,top,SCREEN_WIDTH,SCREEN_HEIGHT)) viewers.insert(id);
    }
}

void sendPickupViews(const std::unordered_set<int>& viewers) {
    for(int id : viewers) {
        const auto viewer=clients.get(id);
        if(viewer) viewer->sendMapInfo(id,viewer->object.location());
    }
}

int API_get_x(lua_State* L) {
    const lua_Integer raw=luaL_checkinteger(L,1);
    luaL_argcheck(L,raw >= 0 && raw <= INT_MAX,1,"id out of range");
    const int id=static_cast<int>(raw);
    WorldStateLock stateLock; // Validate Lua arguments before RAII locks.
    const auto it=clients.get(id);
    if(it) lua_pushinteger(L,it->object.position.x); else lua_pushnil(L);
    return 1;
}
int API_get_y(lua_State* L) {
    const lua_Integer raw=luaL_checkinteger(L,1);
    luaL_argcheck(L,raw >= 0 && raw <= INT_MAX,1,"id out of range");
    const int id=static_cast<int>(raw);
    WorldStateLock stateLock; // Validate Lua arguments before RAII locks.
    const auto it=clients.get(id);
    if(it) lua_pushinteger(L,it->object.position.y); else lua_pushnil(L);
    return 1;
}
int API_SendMessage(lua_State* L) {
    const lua_Integer sender=luaL_checkinteger(L,1);
    const lua_Integer rawReceiver=luaL_checkinteger(L,2);
    luaL_argcheck(L,rawReceiver >= 0 && rawReceiver < MAX_USER,2,"player id out of range");
    const int receiver=static_cast<int>(rawReceiver);
    const char* message=luaL_checkstring(L,3);
    luaL_argcheck(L,lua_isinteger(L,lua_upvalueindex(1)) && sender == lua_tointeger(L,lua_upvalueindex(1)),1,"sender is not this NPC");
    WorldStateLock stateLock; // Validate Lua arguments before RAII locks.
    const auto owner=clients.get(static_cast<int>(sender));
    const auto it=clients.get(receiver);
    if (owner && it && isPlayer(receiver) && it->_state == ST_INGAME && !it->disconnectStarted && !it->transportFailed && world_regions::same(owner->object.location(),it->object.location()))
        it->sendChatPacket(static_cast<int>(sender),message);
    return 0;
}

void disableNpcScript(GAMESESSION& npc,const char* event,const std::string& error) {
    if(npc.monster.scriptDisabled) return;
    npc.monster.scriptDisabled=true; npc.monster.scriptError=error;
    std::cerr << "[AI] Lua disabled npc=" << npc.object._id << " event=" << event << " error=" << error << std::endl;
}
// WorldStateLock serializes activation and retirement of per-awake NPC VMs.
static std::string npcSource;
static bool notifyOnContactOnly=false;
struct RespawnTicket { respawn_policy::Tick due; int id; std::uint64_t generation; };
// Death deadlines are monotonic under WorldStateLock (constant respawn delay).
static std::deque<RespawnTicket> respawns;
#ifdef GMSEV_MASS_METRICS
static int activeCount=0; // All transitions and sampling hold WorldStateLock.
#endif
int npcDirection(GAMESESSION& npc) {
    if(!npc.monster.scriptDisabled) {
        std::lock_guard<std::mutex> scriptGuard(npc.monster._ll);
        std::string error; int direction=0;
        if(npc_script::direction(npc.monster.script.get(),direction,error)) return direction;
        disableNpcScript(npc,"choose_direction",error);
    }
    return rand()%4; // Script failure cannot take down movement for the whole server.
}
void resumeNpcRoaming(GAMESESSION& npc) {
    npc.monster.chaseTarget=-1; npc.monster._isMonsterChase=false;
    if(!npc.monster._isActive || npc.monster._isDie) return;
    const int idx=get_timer_queue_index(npc.object._id);
    std::lock_guard<std::mutex> guard(timerLocks[idx]);
    timerQueues[idx].emplace(TIMER_EVENT{npc.object._id,std::chrono::steady_clock::now()+1s,EV_RANDOM_MOVE,0,npc.monster.generation.load()});
}
void wakeUpMonster(int monId, int playerId) {
    WorldStateLock stateLock;
	//cout << "montser 깨워지냐 " << endl;
	auto it = clients.get(monId);
	std::shared_ptr<GAMESESSION> monster = it;
    if(!monster) return;
    std::lock_guard<std::recursive_mutex> lifeGuard(monster->monster.combatMutex);
    if (monster->monster._isDie || town_npcs::isResident(monster->monster._monType)) return;

	auto player=clients.get(playerId);
    if(!player || !currentWorldPlayer(playerId,player->connectionId) ||
       !world_regions::same(monster->object.location(),player->object.location())) return;
    if(!monster->monster.script && !monster->monster.scriptDisabled) {
        auto loaded=npc_script::loadText(npcSource.c_str(),monId,{API_get_x,API_get_y,API_SendMessage});
        if(!loaded) disableNpcScript(*monster,"wake",loaded.error);
        else monster->monster.script=std::move(loaded.state);
    }

    // Visibility wakes roaming. Only scripts requesting contact events may skip distant notifications.
    if(!notifyOnContactOnly || world_regions::inRange(monster->object.location(),player->object.location(),0)) {
        auto exover=new OVER_EXP;
        exover->_compType=OP_PLAYER_MOVE;
        exover->generation=monster->monster.generation.load();
        exover->_playerId=playerId;
        exover->playerConnectionId=player->connectionId;
        if(!PostQueuedCompletionStatus(g_hiocp,1,monId,&exover->_over)) delete exover;
    }
	if (monster->monster._isActive.exchange(true) == false) {
#ifdef GMSEV_MASS_METRICS
        ++activeCount;
#endif
		int idx = get_timer_queue_index(monster->object._id);
		if (idx < 0 || idx >= TIMER_THREAD_COUNT) {
			cout << "[ERROR] 잘못된 타이머 큐 인덱스: " << idx << endl;
			return;
		}
		std::lock_guard<std::mutex> guard(timerLocks[idx]);
		timerQueues[idx].emplace(TIMER_EVENT{ monId, chrono::steady_clock::now() + 1s, EV_RANDOM_MOVE, 0 , monster->monster.generation.load() });
		//cout << " 큐 등록 끝 " << endl;
	}
}

void trySleepMonster(const std::shared_ptr<GAMESESSION>& monster,int departing=-1) {
    WorldStateLock lock;
    auto& state=monster->monster;
    if(!state._isActive || state._isDie || town_npcs::isResident(state._monType)) return;
    bool resume=false;
    if(departing>=0 && state.chaseTarget==departing) {
        ++state.generation;
        state.chaseTarget=-1;
        state._isMonsterChase=false;
        resume=true;
    }
    for(int id:monster->getNearBySessions()) {
        if(isPlayer(id) && id!=departing) {
            if(resume) resumeNpcRoaming(*monster);
            return;
        }
    }
#ifdef GMSEV_MASS_METRICS
    --activeCount;
#endif
    state._isActive=false;
    state._isMonsterChase=false;
    state.chaseTarget=-1;
    state.script.reset();
    ++state.generation;
}

void doMonsterRandomMoving(int monId) {
    WorldStateLock stateLock;
	auto it = clients.get(monId);
	std::shared_ptr<GAMESESSION> monster = it;
    if(!monster) return;

	if (isPlayer(monId)) return;
	if (monster->monster._isActive == false || monster->monster._isDie || town_npcs::isResident(monster->monster._monType)) return;
	if (monster->monster._isMonsterChase) return;

    const auto old_vl=monster->getNearBySessions();
	short x = monster->object.position.x;
	short y = monster->object.position.y;
	short old_x = x;
	short old_y = y;
	switch (npcDirection(*monster)) {
	case 0: if (x < (world_regions::describe(monster->object.position.region).width - 1)) x++; break;
	case 1: if (x > 0) x--; break;
	case 2: if (y < (world_regions::describe(monster->object.position.region).height - 1)) y++; break;
	case 3:if (y > 0) y--; break;
	}
    if (!field_content::monsterCanStand({monster->object.position.region,x,y})) { x=old_x; y=old_y; }
	monster->object.position.x = x;
	monster->object.position.y = y;

	monster->updateSector(old_x, old_y);

    const auto new_vl=monster->getNearBySessions();
	for (auto pl : new_vl) {
		auto it = clients.get(pl);
		std::shared_ptr<GAMESESSION> vl_other = it;
		if (0 == old_vl.count(pl)) {		// 이동해서 새로 보이는애라면, 
			// 플레이어의 시야에 등장
			vl_other->sendAddPlayerPacket(monster->object._id);	// 걔한테 나(monster) 추가
		}
		else {
			vl_other->sendMovePacket(monster->object._id);	// 그게 아니라면.. 단순히 위치만 업뎃
		}
	}

	for (auto pl : old_vl) {			// 이동 전 뷰리 보면서...
		auto it = clients.get(pl);
		std::shared_ptr<GAMESESSION> vl_other = it;
		if (0 == new_vl.count(pl)) {	// 새 뷰리에 없다면?
			vl_other->_vlL.lock();
			if (0 != vl_other->_viewList.count(monster->object._id)) {	// 만약.. 클라의 뷰리에. 나(monster) 존재한다면
				vl_other->_vlL.unlock();
				vl_other->sendRemoveSessionPacket(monster->object._id);	// 걔한테 나(monster) 지우라고 알리기
			}
			else {
				vl_other->_vlL.unlock();
			}
		}
	}

	using namespace chrono;
	long long current_time = duration_cast<milliseconds>
		(system_clock::now().time_since_epoch()).count();
	if (MAX_USER == monId) {	// 이건 시간출력하는.. 이동 시간 저장용
		//std::cout << "MOVE : " << current_time - monster->last_move_time << "ms.\n";
	}

	//monster->last_move_time = current_time;

    if(new_vl.empty()) trySleepMonster(monster);
}

static town_resident_script::Policy townPolicy;

void initializeTownResidents() {
    WorldStateLock lock;
    std::string scriptError;
    if(!townPolicy.load("town_residents.lua",scriptError))
        std::cerr<<"[WORLD] Resident Lua fallback: "<<scriptError<<std::endl;
    static_assert(town_npcs::baseId >= MAX_USER+NUM_MONSTER,"Resident IDs overlap monsters");
    for(const auto& resident : town_npcs::residents) {
        auto npc=std::make_shared<GAMESESSION>();
        npc->object._id=resident.id; npc->object.position.x=static_cast<short>(resident.x); npc->object.position.y=static_cast<short>(resident.y);
        npc->monster.residentBehaviour.random=static_cast<std::uint32_t>(resident.id); npc->object._hp=npc->object._maxHp=1; npc->monster._monType=resident.type; npc->_state=ST_INGAME;
        sprintf_s(npc->object._name,"%s",resident.name);
        clients.set(resident.id,npc);
        worldSectors.put(resident.id,npc->object.location());
    }
    std::cout << "[WORLD] Clubhouse residents=" << town_npcs::residents.size() << std::endl;
}

bool monsterInit(int count)
{
    if(count>0) {
        std::ifstream input("npc.lua");
        npcSource.assign(std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>());
        auto probe=npc_script::loadText(npcSource.c_str(),MAX_USER,{API_get_x,API_get_y,API_SendMessage});
        if(!probe) {
            std::cerr<<"[STARTUP] npc.lua failed: "<<probe.error<<std::endl;
            return false;
        }
        auto L=probe.state.get();
        lua_pushglobaltable(L);
        lua_pushliteral(L,"notify_on_contact_only");
        lua_rawget(L,-2);
        notifyOnContactOnly=lua_isboolean(L,-1) && lua_toboolean(L,-1);
        lua_pop(L,2);
    }
	cout << "monster initialize begin.\n";
	const auto started = GetTickCount64();
    std::cout << "[STARTUP] Monsters=" << count << " (GMSEV_MONSTER_COUNT; max 200000)" << std::endl;
    for (int i = MAX_USER; i < MAX_USER + count; ++i) {
		auto newMonster = std::make_shared<GAMESESSION>();

		newMonster->object.position=field_content::position(field_content::monsters[i-MAX_USER]);
		newMonster->object._hp = newMonster->object._maxHp = 5;

		newMonster->monster._monType = field_content::monsterTypes[i-MAX_USER];	// 1이면 일반, 2면 훈스터
		newMonster->object._id = i;
		newMonster->_state = ST_INGAME;

		newMonster->monster._isActive = false;
		if (newMonster->monster._monType == 1)
			sprintf_s(newMonster->object._name, "HAM");
		if (newMonster->monster._monType == 2)
			sprintf_s(newMonster->object._name, "HUN");

		clients.set(i,newMonster);

        worldSectors.put(i,newMonster->object.location());
        if ((i-MAX_USER+1)%10000 == 0 || i-MAX_USER+1 == count)
            std::cout << "[STARTUP] Monsters " << i-MAX_USER+1 << "/" << count << " elapsed_ms=" << GetTickCount64()-started << std::endl;
	}
    std::cout << "[STARTUP] Monsters complete elapsed_ms=" << GetTickCount64()-started << std::endl;
    cout << "monster initialize end.\n";
    return true;
}

// timer 함수 =================================================================

bool dispatchDueTimer(int timerIdx,std::chrono::steady_clock::time_point now) {
    std::unique_lock<std::mutex> guard(timerLocks[timerIdx]);
    if(timerQueues[timerIdx].empty() || timerQueues[timerIdx].top().wakeup_time > now) return false;
    const auto event=timerQueues[timerIdx].top(); timerQueues[timerIdx].pop();
    guard.unlock(); // Never hold timer locks during registry lookups or IOCP posting.
    auto npc=clients.get(event.obj_id);
    if(!isMonster(event.obj_id) || !npc || !npc->monster._isActive ||
       !respawn_policy::accepts(event.generation,npc->monster.generation.load(),npc->monster._isDie.load()) || town_npcs::isResident(npc->monster._monType)) return true;
    if(event.event_id == EV_RUN) return true; // Reserved: there is no producer or run behavior.
    auto operation=new OVER_EXP;
    operation->generation=event.generation; operation->_playerId=event.target_id;
    operation->_compType=event.event_id == EV_CHASE ? OP_MONSTER_CHASE : OP_MONSTER_MOVE;
    if(!PostQueuedCompletionStatus(g_hiocp,1,event.obj_id,&operation->_over)) delete operation;
    return true;
}
void doTimer(int timerIdx) {
    using namespace std::chrono;
    auto nextWorldTick=steady_clock::now();
    while(true) {
        while(dispatchDueTimer(timerIdx,steady_clock::now())) {}
        if(timerIdx == 0 && steady_clock::now() >= nextWorldTick) {
            nextWorldTick=steady_clock::now()+1s;
            auto tick=new OVER_EXP; tick->_compType=OP_WORLD_TICK;
            if(!PostQueuedCompletionStatus(g_hiocp,1,0,&tick->_over)) delete tick;
        }
        std::this_thread::sleep_for(10ms);
    }
}
// Production detach uses the old view plus nearby sectors, never the entire NPC registry.
void detachPlayer(GAMESESSION& session) {
    WorldStateLock lock;
    auto candidates=session.getNearBySessions();
    { std::lock_guard<std::mutex> guard(session._vlL);
      candidates.insert(session._viewList.begin(),session._viewList.end()); }
    const int id=session.object._id;
    detachWorldPresence(session,[](int leavingId) { worldSectors.remove(leavingId); },clients.playerSnapshot());
    for(int other:candidates) {
        if(!isMonster(other)) continue;
        auto npc=clients.get(other);
        if(!npc) continue;
        { std::lock_guard<std::mutex> view(npc->_vlL); npc->_viewList.erase(id); }
        trySleepMonster(npc,id);
    }
}

void disconnect(const std::shared_ptr<GAMESESSION>& session) {
    if(!session) return;
    std::lock_guard<std::recursive_mutex> completionGuard(session->completionMutex);
    if (session->disconnectStarted.exchange(true)) return;
    load_trace::event("disconnect_begin",session->object._id,session->connectionId);
    session->transportFailed = true;
    const bool wasInGame = session->_state == ST_INGAME;
    GameObjectState persisted;
    int persistedAccount=0;

    {
        WorldStateLock presenceGuard;
        detachPlayer(*session);
        session->closeTransport();
        persisted=session->object; persistedAccount=session->_userInputId;
        session->_state = ST_FREE;
    } // DB persistence is deliberately outside the world gate.
    if (!wasInGame) {
#ifdef GMSEV_WORKER_TEST
        workerTestObserve(session,"disconnect");
#endif
        return;
    }
    const bool disconnectSaved=update_user_position(persistedAccount, persisted.location(), persisted._seedNum,
        persisted._hp, persisted._level, persisted._exp, persisted._maxHp, persisted._damage);
    load_trace::event("disconnect_saved",session->object._id,session->connectionId,disconnectSaved ? 1 : 0);
	if (disconnectSaved) {
		//cout << "없뎃성공" << endl;
	}
	else cout << "업뎃실패. " << endl;
#ifdef GMSEV_WORKER_TEST
    workerTestObserve(session,"disconnect");
#endif
}

// 받았으면 보낼 준비
#include "region_transition.hpp"
#include "wardrobe_server.hpp"
#include "../../shared/chat_rules.hpp"

void processPacket(const std::shared_ptr<GAMESESSION>& session, char* packetFromC) {
	//cout << "날아온 아이디 확인용 :" << sessionId << endl;
    if(!session || session->disconnectStarted || session->transportFailed) return;
    const int sessionId=session->object._id;
    WorldStateLock stateGuard(std::defer_lock);
#ifdef GMSEV_MASS_METRICS
    const auto beforeLock=mass_probe::now();
    long long locked=0;
#endif
    if(packetFromC[1] != C2S_P_LOGIN) {
        stateGuard.lock();
#ifdef GMSEV_MASS_METRICS
        locked=mass_probe::now();
#endif
        if(session->disconnectStarted || session->transportFailed) return;
    }
    if(packetFromC[1] == C2S_P_LOGIN) {
        if(session->_state != ST_ALLOC) return;
    } else if(session->_state != ST_INGAME) return;

	switch (packetFromC[1]) {
	case C2S_P_LOGIN:
	{	// 로그인 패킷이 날아온거라면 DB 확인
		cs_packet_login* p = reinterpret_cast<cs_packet_login*>(packetFromC);
        const auto loginStarted = GetTickCount64();
        load_trace::event("login_received",sessionId,session->connectionId);
        std::cout << "[LOGIN] Received session=" << sessionId << " bytes=" << static_cast<unsigned>(p->size) << std::endl;
		if (p->version != PROTOCOL_VERSION || !validCharacterKind(p->character_kind) || !validFurColor(p->fur_color) || !validEyeStyle(p->eye_style) || !validScarfStyle(p->scarf_style) || p->inputId < 0 || !login_input::nickname(p->name, sizeof(p->name))) {
            sc_packet_login_fail fail{};
            fail.size = sizeof(fail);
            fail.type = S2C_P_LOGIN_FAIL;
            session->registerSend(&fail);
            break;
        }

		int dbUserX = 0, dbUserY = 0, dbUserHp = 0, dbUserLevel = 0,
			dbUserExp = 0, dbUserSeedNum = 0, dbUserMaxHp = 0, dbUserDamage = 0;
		int dbId = p->inputId;

		std::cout << "[LOGIN] DB lookup begin session=" << sessionId << std::endl;
        const auto loginResult = load_or_create_user(
            [&]() {
                return get_DB_login_info(dbId, dbUserX, dbUserY, dbUserHp, dbUserLevel,
                    dbUserExp, dbUserSeedNum, dbUserMaxHp, dbUserDamage);
            },
            [&]() { return insert_new_user(dbId, p->name); });
        std::cout << "[LOGIN] DB lookup end session=" << sessionId << " result=" << static_cast<int>(loginResult) << " elapsed_ms=" << GetTickCount64()-loginStarted << std::endl;
        load_trace::event("login_db_done",sessionId,session->connectionId,GetTickCount64()-loginStarted);
        if (loginResult != LoginLookupResult::Found) {
            sc_packet_login_fail fail{};
            fail.size = sizeof(fail);
            fail.type = S2C_P_LOGIN_FAIL;
            session->registerSend(&fail);
            // Stay connected for retry; do not save an uninitialized character.
            break;
        }

        avatar_appearance::Value loginAppearance{p->character_kind,p->fur_color,p->eye_style,p->scarf_style};
        const auto appearanceReadStarted=load_trace::now();
        appearance_storage::Read savedAppearance{appearance_storage::Status::Error,{}};
        try {
            auto* store=appearance_storage::active.load(std::memory_order_acquire);
            if(store) savedAppearance=store->read(dbId);
        } catch(...) { savedAppearance.status=appearance_storage::Status::Error; }
        load_trace::event("login_appearance_read",sessionId,session->connectionId,load_trace::now()-appearanceReadStarted);
        if(savedAppearance.status==appearance_storage::Status::Found && avatar_appearance::valid(savedAppearance.value))
            loginAppearance=savedAppearance.value;
        else if(savedAppearance.status!=appearance_storage::Status::Missing && savedAppearance.status!=appearance_storage::Status::Unavailable) {
            sc_packet_login_fail fail{}; fail.size=sizeof(fail); fail.type=S2C_P_LOGIN_FAIL;
            session->registerSend(&fail); break;
        }
        GameObjectState persisted;
        const auto commitWait=load_trace::now();
        {
            WorldStateLock commitGuard;
            load_trace::event("login_commit_wait",sessionId,session->connectionId,load_trace::now()-commitWait);
            if(session->disconnectStarted || session->transportFailed) break;
            const auto restored=database_position::restoreLegacy(dbUserX,dbUserY);
            dbUserX=restored.legacy.x; dbUserY=restored.legacy.y;
            session->_userInputId = dbId;
            session->object.setAppearance(loginAppearance);
            session->object.position=restored.position;
            session->object._hp = dbUserHp;
            session->object._level = dbUserLevel;
            session->object._exp = dbUserExp;
            session->object._seedNum = dbUserSeedNum;
            session->object._maxHp = dbUserMaxHp;
            session->object._damage = dbUserDamage;
            session->monster._monType = 0;

            strncpy_s(session->object._name, p->name, MAX_ID_LENGTH - 1);
            //session->sendMapInfo(session->object._id,session->object.location());

            OVER_EXP* ov = new OVER_EXP;
            ov->_compType = OP_LOGIN_OK;
            ov->owner=session;
            ov->traceQueuedAt=load_trace::now();
            load_trace::event("login_queued",sessionId,session->connectionId);
            if (!PostQueuedCompletionStatus(g_hiocp,1,sessionId,&ov->_over)) {
                std::cerr << "[LOGIN] Completion enqueue failed: " << GetLastError() << std::endl;
                delete ov;
                sc_packet_login_fail fail{};
                fail.size = sizeof(fail);
                fail.type = S2C_P_LOGIN_FAIL;
                session->registerSend(&fail);
                break;
            }
            std::cout << "[LOGIN] Completion queued session=" << sessionId << std::endl;
            persisted=session->object;
        }

		if (update_user_position(dbId, persisted.location(), persisted._seedNum,
			persisted._hp, persisted._level, persisted._exp, persisted._maxHp, persisted._damage)) {
			//cout << "없뎃성공" << endl;
		}
		else cout << "업뎃실패. " << endl;
	}
	break;
	case C2S_P_MOVE:
	{
		cs_packet_move* p = reinterpret_cast<cs_packet_move*>(packetFromC);

		        const auto before=session->object.location();
        auto next=before;
        switch(p->direction) {
        case 0: --next.y; break;
        case 1: ++next.y; break;
        case 2: --next.x; break;
        case 3: ++next.x; break;
        }
        if(playerCanMove(next)) {
            using field_pickups::Kind;
            const auto pickup=collectFieldPickup(next);
            if(pickup!=Kind::None) {
                auto& object=session->object;
                switch(pickup) {
                case Kind::Seed: ++object._seedNum; break;
                case Kind::Droppings: if(object._hp>0) --object._hp; break;
                case Kind::Potion: if(object._hp<object._maxHp) ++object._hp; break;
                default: break;
                }
                session->sendStatChange(static_cast<int>(pickup));
                std::unordered_set<int> viewers;
                addPickupViewers(next,viewers,sessionId);
                sendPickupViews(viewers);
            }
            if(world_layout::portal(next)) {
                transitionRegion(*session,next,p->move_time);
                break;
            }
            session->object.position=next;
        }
        session->updateSector(static_cast<short>(before.x),static_cast<short>(before.y));
		unordered_set<int> _near_vlist = session->getNearBySessions();
		const auto& nearMonsterList = _near_vlist;

		session->_vlL.lock();
		unordered_set<int> _oldVl = session->_viewList;	// 지금 유저의. 이전 시야를 백업해둔다..
		session->_vlL.unlock();

		session->sendMovePacket(sessionId, p->move_time);	// 나한테 나 움직였다고 알리기
#ifdef GMSEV_MASS_METRICS
        mass_probe::record(sessionId,p->move_time,beforeLock,locked);
#endif
		session->sendMapInfo(session->object._id,session->object.location());

		for (auto& pl : _near_vlist) {	// nearlist돌면서... (이거 상대방기준임****)
			auto it = clients.get(pl);
			std::shared_ptr<GAMESESSION> near_other = it;
            if(!near_other) continue;
			if (isPlayer(pl)) {			// 플레이어라면...
				near_other->_vlL.lock();
				if (near_other->_viewList.count(sessionId)) {	// 만약에.. 전에도 있던애라면? 이미 상대방이 나를 보고있던 거라면?
					near_other->_vlL.unlock();
					near_other->sendMovePacket(sessionId);	// 움직임 전송
				}
				else {									// 그게 아니라.. 전에 없던애.. 내가 움직여서 상대방이 내가 새로 보인다면?
					near_other->_vlL.unlock();
					near_other->sendAddPlayerPacket(sessionId);	// 새로등장한거니까 움직임전송x -> 상대한테 나 추가하기!!
				}
			}
			else if (isMonster(pl)) {						// npc라면?
				wakeUpMonster(near_other->object._id, session->object._id);	// 깨운다(왜냐면 npc니까.. 얼려진상태로 있는게 디폴트임)
			}

			if (_oldVl.count(pl) == 0)			// 만약에.. 내가 움직여서.내가 새롭게 본 상대가 있다?
				session->sendAddPlayerPacket(pl);	// 걔도 추가해준담..
		}

		for (auto& pl : _oldVl) {			// oldvlist 돌면서...
			auto it = clients.get(pl);
			std::shared_ptr<GAMESESSION> old_other = it;
            if(!old_other) { session->sendRemoveSessionPacket(pl); continue; }
			if (0 == _near_vlist.count(pl)) {				// 만약에.. 지금도 보이는게 아니라면?
				session->sendRemoveSessionPacket(pl);	// 나한테 걔를 지워주자..
				if (isPlayer(pl))									// 상대가 플레이어라면
					old_other->sendRemoveSessionPacket(sessionId);// 상대에서 나를 지워주자..
				if (isMonster(pl))
					trySleepMonster(old_other,sessionId);
			}
		}

		vector<shared_ptr<GAMESESSION>> targets;
		int myX = session->object.position.x;
		int myY = session->object.position.y;
		for (int id : nearMonsterList) {
			if (isPlayer(id)) continue;
			if (targets.size() >= MAX_NEAR_MONSTERS) break;

			auto it = clients.get(id);
			if (it == nullptr) continue;

			std::shared_ptr<GAMESESSION> monster = it;
    if(!monster) return;

			int dx = abs(monster->object.position.x - myX);
			int dy = abs(monster->object.position.y - myY);

			if (town_npcs::hostile(monster->monster._monType) && !monster->monster._isDie && world_regions::combatAllowed(session->object.location()) && world_regions::inRange(session->object.location(),monster->object.location(),2) && dx <= 2 && dy <= 2) targets.push_back(monster);
		}

		//cout << " 공격가능 몬스터 수 : " << targets.size() << endl;
		int tempCnt = 0;
		const int cnt = static_cast<int>(targets.size());
		nearMonsterInfo nearMons[MAX_NEAR_MONSTERS]{};
		for (auto& target : targets) {
			nearMons[tempCnt].monHp = target->object._hp;
			nearMons[tempCnt].monId = target->object._id;
			nearMons[tempCnt].monType = target->monster._monType;
			tempCnt++;
		}
		session->sendMonsterNearPacket(nearMons, cnt);


	}
	break;
	case C2S_P_ATTACK:
	{
        if (session->_state != ST_INGAME) break;
        if (!world_regions::combatAllowed(session->object.location())) { session->sendAttackFeedback(AttackFeedback::SafeZone); break; }
        if (session->object._seedNum <= 0) { session->sendAttackFeedback(AttackFeedback::NoSeeds); break; }
		unordered_set<int> viewList = session->getNearBySessions();
		vector<shared_ptr<GAMESESSION>> targets;

		int myX = session->object.position.x;
		int myY = session->object.position.y;

		for (int id : viewList) {
			if (isPlayer(id)) continue;
			if (targets.size() >= MAX_NEAR_MONSTERS) break;

			auto it = clients.get(id);
			if (it == nullptr) continue;

			std::shared_ptr<GAMESESSION> monster = it;
    if(!monster) return;
			int dx = abs(monster->object.position.x - myX);
			int dy = abs(monster->object.position.y - myY);

			if (town_npcs::hostile(monster->monster._monType) && !monster->monster._isDie && world_regions::combatAllowed(session->object.location()) && world_regions::inRange(session->object.location(),monster->object.location(),2) && dx <= 2 && dy <= 2) targets.push_back(monster);	// 범위 설정
		}

		//cout << "주변 몬스터 수 : " << targets.size() << endl;
        if (targets.empty()) { session->sendAttackFeedback(AttackFeedback::NoTarget); break; }
		for (auto& target : targets) {
            std::lock_guard<std::recursive_mutex> healthGuard(target->monster.combatMutex);
            if (session->disconnectStarted || session->transportFailed || session->object._seedNum <= 0) break;
            const auto hit=combat_rules::apply(target->object._hp,session->object._seedNum,session->object._damage);
            if (!hit.applied) continue;
            auto audience=target->getNearBySessions();
            audience.insert(sessionId);
            bool rewarded=false;
            if (hit.died) {
#ifdef GMSEV_MASS_METRICS
                if(target->monster._isActive) --activeCount;
#endif
                markMonsterDead(target->monster,respawn_policy::now());
                target->monster.script.reset();
                respawns.push_back({target->monster.respawnAt,target->object._id,target->monster.generation.load()});
                rewarded=player_progression::rewardKill(session->object._level,session->object._exp,target->monster._monType);
            }
            publishCombat(*target,sessionId,session->object._seedNum,hit.died,audience);
            if(rewarded) session->sendStatChange(0); // No pickup animation for a combat reward.
			if (target->object._hp <= 0) {
				target->object._hp = 0;
				target->monster._isDie = true;
				target->monster._isActive = false;


			}
			else {

				auto path = findPathAStar(target->object.location(),session->object.location());
				if (!path.empty() && path.size() > 1) {
					// path[0] = 현재 위치, path[1] = 다음 목적지
					int next_x = path[1].first;
					int next_y = path[1].second;
					target->monster._nextMonX = next_x;
					target->monster._nextMonY = next_y;
					session->sendMovePacket(target->object._id);
					++target->monster.generation; // Replace any earlier chase route.
					target->monster._isMonsterChase = true;
                    target->monster.chaseTarget = sessionId;

					// 타이머에 chase 등록
					int idx = target->object._id % TIMER_THREAD_COUNT;
					std::lock_guard<std::mutex> guard(timerLocks[idx]);
					timerQueues[idx].emplace(TIMER_EVENT{ target->object._id,
						chrono::steady_clock::now() + 100ms, EV_CHASE, session->object._id , target->monster.generation.load() });
				}
			}
		}

		int tempCnt = 0;
		const int cnt = static_cast<int>(targets.size());
		nearMonsterInfo nearMons[MAX_NEAR_MONSTERS]{};

		for (auto& target : targets) {
			nearMons[tempCnt].monHp = target->object._hp;
			nearMons[tempCnt].monId = target->object._id;
			nearMons[tempCnt].monType = target->monster._monType;
			tempCnt++;
		}
		session->sendMonsterNearPacket(nearMons, cnt);
        const auto persisted=session->object;
        const int persistedAccount=session->_userInputId;
        stateGuard.unlock(); // DB I/O must not block the world gate.
		if (update_user_position(persistedAccount, persisted.location(), persisted._seedNum,
			persisted._hp, persisted._level, persisted._exp, persisted._maxHp, persisted._damage)) {
			//cout << "없뎃성공" << endl;
		}
		else cout << "업뎃실패. " << endl;
	}
	break;
    case C2S_P_CHAT: {
        const auto& p=*reinterpret_cast<const cs_packet_chat*>(packetFromC);
        std::string message;
        if(!chat_rules::decode(p.message,message) || !chat_rules::admit(GetTickCount64(),session->nextChatAt))break;
        for(const auto& entry:clients.playerSnapshot()) {
            const auto& client=entry.second;
            if(client && entry.first<MAX_USER && client->_state==ST_INGAME && !client->disconnectStarted
                && client->object.location().region==session->object.location().region)
                client->sendChatPacket(sessionId,message.c_str());
        }
        break;
    }
    case C2S_P_APPEARANCE:
        processAppearanceRequest(*session,*reinterpret_cast<const cs_packet_appearance*>(packetFromC),stateGuard);
        break;
	case C2S_P_TELEPORT:
	{
        const auto& request=*reinterpret_cast<const cs_packet_teleport*>(packetFromC);
        const auto result=session->travel.request(request.requestId,request.action,session->object.location(),
            [&](world_regions::Position target) { return transitionRegion(*session,target); });
        sc_packet_travel_result response{};
        response.size=sizeof(response); response.type=S2C_P_TRAVEL_RESULT;
        response.requestId=request.requestId; response.result=result;
        session->registerSend(&response);
	}
	break;
	}
}

void serviceTownResidents(respawn_policy::Tick now) {
    WorldStateLock lock;
    for(const auto& home : town_npcs::residents) {
        auto npc=clients.get(home.id);
        if(!npc || npc->_state!=ST_INGAME || npc->monster._isDie || npc->object.location().region!=world_regions::Id::Clubhouse) continue;
        const auto oldAudience=npc->getNearBySessions();
        bool watched=false;
        for(int id : oldAudience) if(isPlayer(id)) { watched=true; break; }
        if(!watched) { npc->monster.residentBehaviour.next=now+2000; continue; }
        const auto step=town_behaviour::tick(home,npc->object.position.x,npc->object.position.y,npc->monster.residentBehaviour,now,[&](int x,int y) {
            for(int candidate:worldSectors.nearby({npc->object.location().region,x,y},1)) {
                const auto other=clients.get(candidate);
                if(other && other.get()!=npc.get() && other->_state==ST_INGAME && !other->disconnectStarted &&
                   world_regions::same(npc->object.location(),other->object.location()) && std::abs(other->object.position.x-x)<=1 && std::abs(other->object.position.y-y)<=1) return true;
            }
            return false;
        },[](int type,int roll){
            std::string error;
            const auto choice=townPolicy.choose(type,roll,error);
            if(!error.empty())std::cerr<<"[WORLD] Resident Lua fallback: "<<error<<std::endl;
            return choice;
        });
        if(!step.moved) continue;
        const auto oldX=npc->object.position.x,oldY=npc->object.position.y;
        npc->object.position.x=static_cast<short>(step.x); npc->object.position.y=static_cast<short>(step.y); npc->updateSector(oldX,oldY);
        const auto audience=npc->getNearBySessions();
        forWorldPlayers(oldAudience,[&](GAMESESSION& viewer) { if(!audience.count(viewer.object._id)) viewer.sendRemoveSessionPacket(home.id); });
        forWorldPlayers(audience,[&](GAMESESSION& viewer) {
            bool visible; { std::lock_guard<std::mutex> view(viewer._vlL); visible=viewer._viewList.count(home.id)!=0; }
            if(visible) viewer.sendMovePacket(home.id); else viewer.sendAddPlayerPacket(home.id);
        });
    }
}

void serviceRespawns() {
    WorldStateLock stateLock;
    static std::mutex serviceMutex;
    std::lock_guard<std::mutex> serviceGuard(serviceMutex);
    const auto now=respawn_policy::now();
#ifdef GMSEV_MASS_METRICS
    std::cout<<"[MASS] active="<<activeCount<<std::endl;
#endif
    serviceTownResidents(now);
    std::unordered_set<int> pickupViewers;
    for(auto position : restorePickups(now)) addPickupViewers(position,pickupViewers);
    sendPickupViews(pickupViewers);
    while(!respawns.empty() && respawns.front().due<=now) {
        const auto ticket=respawns.front();
        respawns.pop_front();
        auto it=clients.get(ticket.id);
        if(!it || ticket.generation!=it->monster.generation.load()) continue;
        auto monster=it;
        std::lock_guard<std::recursive_mutex> lifeGuard(monster->monster.combatMutex);
        const short oldX=monster->object.position.x,oldY=monster->object.position.y;
        if(!reviveMonster(monster->object,monster->monster,now)) continue;
        monster->updateSector(oldX,oldY);
        { std::lock_guard<std::mutex> viewGuard(monster->_vlL); monster->_viewList.clear(); }
        forWorldPlayers(monster->getNearBySessions(),[&](GAMESESSION& viewer) {
            viewer.sendAddPlayerPacket(monster->object._id);
            wakeUpMonster(monster->object._id,viewer.object._id);
        });
        std::cout << "[WORLD] Monster respawn id=" << monster->object._id << " generation=" << monster->monster.generation.load() << std::endl;
    }
}

void workerThread(HANDLE iocp) {
	while (true) {
		DWORD numBytes;
		ULONG_PTR key;
		WSAOVERLAPPED* over = nullptr;
		BOOL ret = GetQueuedCompletionStatus(iocp, &numBytes, &key, &over, INFINITE);
        const DWORD completionError=ret ? ERROR_SUCCESS : GetLastError();
#ifdef GMSEV_MASS_METRICS
        mass_probe::dequeued=mass_probe::now();
#endif
        if(ret && !over && numBytes == 0 && key == 0) return; // Internal posted worker-stop signal.
		if (over == nullptr) {
			cout << "[ERROR] GetQueuedCompletionStatus returned null overlapped\n";
			continue;
		}

		OVER_EXP* overEx = reinterpret_cast<OVER_EXP*>(over);
        std::unique_ptr<OVER_EXP> sessionOperation;
        std::shared_ptr<GAMESESSION> completionOwner;
        std::unique_lock<std::recursive_mutex> completionGuard;
        if(sessionCompletionType(overEx->_compType)) {
            sessionOperation.reset(overEx); // Frees success, cancellation and ignored completions once.
            completionOwner=overEx->owner;
            if(!completionOwner) continue;
            if(releaseSendCompletionWithoutLock(*overEx,key,ret!=FALSE,numBytes)) {
                if(load_trace::enabled()) {
                    static std::atomic<std::uint64_t> sampledFastSends{0};
                    const auto count=sampledFastSends.fetch_add(1,std::memory_order_relaxed)+1;
                    if(count%4096==0) load_trace::event("send_fast_sample",-1,0,count);
                }
                continue; // sessionOperation releases the operation and original owner, exactly once.
            }
            const auto sessionWait=load_trace::now();
            if(overEx->_compType==OP_LOGIN_OK) load_trace::event("login_dequeued",completionOwner->object._id,completionOwner->connectionId,overEx->traceQueuedAt ? sessionWait-overEx->traceQueuedAt : 0);
            completionGuard=std::unique_lock<std::recursive_mutex>(completionOwner->completionMutex);
            if(overEx->_compType==OP_LOGIN_OK) load_trace::event("login_session_wait",completionOwner->object._id,completionOwner->connectionId,load_trace::now()-sessionWait);
            if(overEx->_compType == OP_RECV) completionOwner->recvPending=false;
            const auto decision=classifySessionCompletion(*overEx,key,ret != FALSE,numBytes);
            if(decision == SessionCompletion::Ignore) {
#ifdef GMSEV_WORKER_TEST
                workerTestObserve(completionOwner,"ignored");
#endif
                continue;
            }
            if(decision == SessionCompletion::Disconnect) {
                load_trace::event(ret && overEx->_compType==OP_RECV && numBytes==0 ? "recv_eof" : "completion_disconnect",completionOwner->object._id,completionOwner->connectionId,completionError);
                if(ret == FALSE) std::cerr << "[NET] Completion failed session=" << completionOwner->object._id
                    << " connection=" << completionOwner->connectionId << " error=" << completionError << std::endl;
                disconnect(completionOwner); continue;
            }
        } else if(ret == FALSE) {
            if(overEx->_compType == OP_ACCEPT) std::cerr << "[NET] Accept completion failed" << std::endl;
            else delete overEx;
            continue;
        }
        WorldStateLock aiWorldLock(std::defer_lock);
        if(overEx->_compType == OP_MONSTER_MOVE || overEx->_compType == OP_MONSTER_CHASE ||
           overEx->_compType == OP_PLAYER_MOVE || overEx->_compType == OP_NPC_RUN || overEx->_compType == OP_WORLD_TICK)
            aiWorldLock.lock(); // Must precede the NPC combat lock below.
        std::shared_ptr<GAMESESSION> aiOwner;
        std::unique_lock<std::recursive_mutex> aiGuard;
        if(overEx->_compType == OP_MONSTER_MOVE || overEx->_compType == OP_MONSTER_CHASE ||
           overEx->_compType == OP_PLAYER_MOVE || overEx->_compType == OP_NPC_RUN) {
            auto it=clients.get(static_cast<int>(key));
            if(!it) { delete overEx; continue; }
            aiOwner=it;
            aiGuard=std::unique_lock<std::recursive_mutex>(aiOwner->monster.combatMutex);
            if(!respawn_policy::accepts(overEx->generation,aiOwner->monster.generation.load(),aiOwner->monster._isDie.load())) {
#ifdef GMSEV_WORKER_TEST
                workerTestObserve(aiOwner,"stale-ai");
#endif
                delete overEx; continue;
            }
        }
		#ifdef GMSEV_WORKER_TEST
        const auto observedType=overEx->_compType;
#endif
        switch (overEx->_compType) {
        case OP_WORLD_TICK: { serviceRespawns(); delete overEx; break; }
        case OP_NPC_RUN: { delete overEx; break; } // Reserved event has no behavior yet.

		case OP_ACCEPT:
		{
            auto newPlayer=std::make_shared<GAMESESSION>();
            newPlayer->_socket=gCliSocket;
            const int clientId=clients.allocatePlayer(newPlayer);
            if(clientId != -1) {
				CreateIoCompletionPort(reinterpret_cast<HANDLE>(gCliSocket), iocp, clientId, 0);
				if (!newPlayer->registerRecv()) disconnect(newPlayer);
#ifdef GMSEV_WORKER_TEST
                workerTestObserve(newPlayer,"accept");
#endif
			}
			else {
				cout << " 유저 MAX " << endl;
			}
            if(clientId == -1) newPlayer->closeTransport();
            gCliSocket = WSASocket(AF_INET, SOCK_STREAM, 0, NULL, 0, WSA_FLAG_OVERLAPPED);
			ZeroMemory(&gOverExp._over, sizeof(gOverExp._over));
			int addr_size = sizeof(SOCKADDR_IN);
			AcceptEx(gServerSocket, gCliSocket, gOverExp._sendBuf,
				0, addr_size + 16, addr_size + 16, 0, &gOverExp._over);
		}
		break;
		case OP_RECV:
		{
            auto cli=completionOwner;
			int remainData = numBytes + cli->_prevRemainData;

			OVER_EXP* recv_over = overEx;
			//cout << " workerThread (OP_RECV) 확인용 " << key << " " << cli->object._id << endl;
			char* p = recv_over->_sendBuf;
			bool invalidPacket = false;
			while (remainData > 0) {
				const auto packetSize = static_cast<std::uint8_t>(p[0]);
				if (packetSize < PACKET_HEADER_SIZE || packetSize > BUF_SIZE) {
					invalidPacket = true;
					break;
				}
				if (packetSize > remainData) break;
				if (!is_valid_client_packet(static_cast<std::uint8_t>(p[1]), packetSize)) {
					invalidPacket = true;
					break;
				}
				processPacket(cli, p);
				p += packetSize;
				remainData -= packetSize;
			}
			if (invalidPacket) {
				disconnect(completionOwner);
				continue;
			}
			cli->_prevRemainData = remainData;

			if (remainData > 0) {
				memcpy(cli->fragmentBuffer(), p, remainData);
			}
			#ifdef GMSEV_WORKER_TEST
            workerTestObserve(cli,"receive");
#endif
            if (!cli->registerRecv()) disconnect(completionOwner);
		}
		break;
		case OP_LOGIN_OK:
		{
			//cout << " 로그인 성공 !!!! " << endl;
            auto session=completionOwner;
            const auto presenceWait=load_trace::now();
            WorldStateLock presenceGuard;
            load_trace::event("login_presence_wait",session->object._id,session->connectionId,load_trace::now()-presenceWait);

            if (session->disconnectStarted || session->transportFailed || session->_state != ST_ALLOC) {
                // Released by sessionOperation.
                break;
            }
            session->sendSessionLoginPacket();	// 나한테 정보전송 -> 그래야 내가본다
			session->sendSessioLoginOkPacket();
            if (session->transportFailed || session->disconnectStarted) {
                // Released by sessionOperation.
                disconnect(completionOwner);
                break;
            }
            session->_state = ST_INGAME;
            load_trace::event("login_ready",session->object._id,session->connectionId);
            std::cout << "[LOGIN] Success sends accepted session=" << key << std::endl;
            // Released by sessionOperation.
			session->sendMapInfo(session->object._id,session->object.location()); // 맵 정보

            worldSectors.put(session->object._id,session->object.location());

			// 이제 브로드캐스팅
			std::unordered_set<int> _near = session->getNearBySessions();
			for (auto& pl : _near) {	// 그리고 나서.... -> 로그인한유저 근처에 있는 애들한테 정보보내기
				auto it2 = clients.get(pl);
				std::shared_ptr<GAMESESSION> other = it2;
                if(!other) continue;
				if (ST_INGAME != other->_state) continue;	// 접속중인애들한테만!!

				if (other->object._id == session->object._id) // 나는 제외
					continue;
				if (false == isCanSee(session->object._id, other->object._id))	// 내가 안보여도 제외
					continue;

				if (isPlayer(other->object._id)) // 걔가 플레이어면?
					other->sendAddPlayerPacket(session->object._id);	// 상대한테 내가왔다고 알린다.
				else if (isMonster(pl)) {
					wakeUpMonster(other->object._id, session->object._id);	// 깨운다(왜냐면 npc니까..     얼려진상태로 있는게 디폴트임)
				}
				session->sendAddPlayerPacket(other->object._id);	//이제 나한테.. 상대방정보 알리기
			}
            load_trace::event("login_presence_done",session->object._id,session->connectionId);
#ifdef GMSEV_WORKER_TEST
            workerTestObserve(session,"login");
#endif
		}
		break;
		case OP_LOGIN_FAIL:
		{
#ifdef GMSEV_WORKER_TEST
            workerTestObserve(completionOwner,"probe");
#endif

		}
		break;
		case OP_SEND:
		{
            // Released by sessionOperation.
		}
		break;
		case OP_PLAYER_MOVE:
		{
            if(!currentWorldPlayer(overEx->_playerId,overEx->playerConnectionId)) { delete overEx; break; }
			if (over == nullptr) {
				cout << "[ERROR] overlapped 포인터가 null입니다!" << endl;
				break;
			}
			if (overEx == nullptr) {
				cout << "[ERROR] ex_over is nullptr!" << endl;
				break;
			}
			if (not isMonster(key)) {
				delete overEx;
				break;
			}
			//cout << "OP_PLAYER_MOVE ?? " << endl;
			//if (not is_npc(key)) break;

			auto it = clients.get(key);
			if (it == nullptr) { delete overEx; break; }
			std::shared_ptr<GAMESESSION> npc = it;

			if (!npc || !npc->monster._isActive || npc->monster._isDie || town_npcs::isResident(npc->monster._monType)) { delete overEx; break; }
            auto notifyingPlayer=clients.get(overEx->_playerId);
            if(!notifyingPlayer || !world_regions::same(npc->object.location(),notifyingPlayer->object.location())) { delete overEx; break; }
			//if (npc->_is_npc_run) break;

            if(!npc->monster.scriptDisabled) {
                std::lock_guard<std::mutex> scriptGuard(npc->monster._ll);
                std::string error;
                if(!npc_script::notify(npc->monster.script.get(),overEx->_playerId,overEx->playerConnectionId,error))
                    disableNpcScript(*npc,"event_player_move",error);
            }
			delete overEx;
		}
		break;
		case OP_MONSTER_MOVE:
		{
			using namespace chrono;

			auto it_mon = clients.get(key);
			std::shared_ptr<GAMESESSION> monster = it_mon;

			int monsterId = static_cast<int>(key);

			if (not monster->monster._isMonsterChase) {
				doMonsterRandomMoving(monsterId);	// 그 키 가진 npc 랜덤으로 움직이게 만들기
				int idx = monsterId % TIMER_THREAD_COUNT;
				std::lock_guard<std::mutex> guard(timerLocks[idx]);
                if(monster->monster._isActive && !monster->monster._isDie)
				timerQueues[idx].emplace(TIMER_EVENT{ monsterId, steady_clock::now() + 1s, EV_RANDOM_MOVE, 0 , monster->monster.generation.load() });
			}
			delete overEx;
			break;
		}
		case OP_MONSTER_CHASE:
		{
			int targetPlayerId = overEx->_playerId;
			// 여기에.. 몬스터가 쫓아가는?
			//cout << "monster[" << key << "]가 플레이어" << targetPlayerId << " chasing 중.. " << endl;
			if (over == nullptr) {
				cout << "[ERROR] overlapped 포인터가 null입니다!" << endl;
				break;
			}
			auto it_mon = clients.get(key);
			if (it_mon == nullptr) { delete overEx; break; }

			std::shared_ptr<GAMESESSION> monster = it_mon;
			if (!monster->monster._isActive || monster->monster.chaseTarget != targetPlayerId || town_npcs::isResident(monster->monster._monType)) { delete overEx; break; }
			monster->monster._isMonsterChase = true;
            monster->monster.chaseTarget = targetPlayerId;

            auto target = clients.get(targetPlayerId);
            if (!target || target->_state != ST_INGAME || target->disconnectStarted || target->transportFailed ||
                !world_regions::same(monster->object.location(),target->object.location()) || !world_regions::combatAllowed(target->object.location()) || monster->monster._isDie ||
                !field_content::monsterCanStand({monster->object.position.region,monster->monster._nextMonX,monster->monster._nextMonY})) {
                monster->monster.chaseTarget = -1;
                monster->monster._isMonsterChase = false;
                trySleepMonster(monster);
                if(monster->monster._isActive) resumeNpcRoaming(*monster);
                delete overEx;
                break;
            }
            const short previousX=monster->object.position.x,previousY=monster->object.position.y;
            monster->object.position.x = monster->monster._nextMonX;
            monster->object.position.y = monster->monster._nextMonY;
            monster->updateSector(previousX,previousY);
            std::shared_ptr<GAMESESSION> player=target;
			player->sendMovePacket(monster->object._id);

			if (isMonSee(monster->object._id, targetPlayerId)) {
				shared_ptr<GAMESESSION> player = clients.get(targetPlayerId);
				auto path = findPathAStar(monster->object.location(),player->object.location());
				if (!path.empty() && path.size() > 1) {
					monster->monster._nextMonX = path[1].first;
					monster->monster._nextMonY = path[1].second;

					int idx = monster->object._id % TIMER_THREAD_COUNT;
					std::lock_guard<std::mutex> guard(timerLocks[idx]);
					timerQueues[idx].emplace(TIMER_EVENT{ monster->object._id, chrono::steady_clock::now() + 1s
						, EV_CHASE, targetPlayerId , monster->monster.generation.load() });
				} else resumeNpcRoaming(*monster);
			}
			else if (not isMonSee(monster->object._id, targetPlayerId)) {
				//cout << " 시야에서 사라져서 쫓아가기 중단.. " << endl;
                resumeNpcRoaming(*monster);
			}
            delete overEx;
			break;
		}
		}

#ifdef GMSEV_WORKER_TEST
        if(aiOwner) workerTestObserve(aiOwner,observedType == OP_PLAYER_MOVE ? "notify" : "ai");
#endif
	}
}


// main =============================================================
#ifdef GMSEV_ISOLATED_GUI_SERVER
#include "../../shared/isolated_gui_load.hpp"
#endif
int main(int argc, char* argv[])
{
    const bool startupCheck = argc == 2 && std::strcmp(argv[1],"--startup-check") == 0;
    int count = 0;
    char* setting = nullptr;
    size_t settingLength = 0;
    const auto settingError = _dupenv_s(&setting,&settingLength,"GMSEV_MONSTER_COUNT");
    const bool validSetting = settingError == 0 && startup_config::monsterCount(setting,count);
    std::free(setting);
    if (!validSetting) {
        std::cerr << "[STARTUP] GMSEV_MONSTER_COUNT must be an integer from 0 to 200000.\n";
        return 1;
    }
	if (!startupCheck && !initializeDB()) {
		cout << " DB연결 실패..." << endl;
		return -1;
	}
	else if (!startupCheck) cout << " DB연결 성공!" << endl;

    if (startupCheck) std::cout << "[STARTUP] Check mode: no DB or network.\n";
    std::cout << "[STARTUP] Field monsters capped at " << field_content::monsters.size() << " (requested=" << count << ")." << std::endl;
    const bool monstersReady = monsterInit((std::min)(count,static_cast<int>(field_content::monsters.size())));
    if (monstersReady) { initializeMap(); initializeTownResidents(); }
    if (startupCheck || !monstersReady) {
        clients.clear();
        if (!startupCheck) finalizeDB();
        return monstersReady ? 0 : 1;
    }

	WSADATA WSAData;
	WSAStartup(MAKEWORD(2, 2), &WSAData);
	gServerSocket = WSASocket(AF_INET, SOCK_STREAM, 0, NULL, 0, WSA_FLAG_OVERLAPPED);
	SOCKADDR_IN server_addr;
	memset(&server_addr, 0, sizeof(server_addr));
	server_addr.sin_family = AF_INET;
	server_addr.sin_port = htons(GAME_PORT);
	server_addr.sin_addr.S_un.S_addr = INADDR_ANY;
#ifdef GMSEV_ISOLATED_GUI_SERVER
    server_addr.sin_port=htons(isolated_gui_load::port);
    server_addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
#endif
	    if (bind(gServerSocket,reinterpret_cast<sockaddr*>(&server_addr),sizeof(server_addr)) == SOCKET_ERROR) {
        std::cerr << "[STARTUP] Bind failed error=" << WSAGetLastError() << std::endl;
        closesocket(gServerSocket); WSACleanup(); finalizeDB(); return 1;
    }
	    if (listen(gServerSocket,SOMAXCONN) == SOCKET_ERROR) {
        std::cerr << "[STARTUP] Listen failed error=" << WSAGetLastError() << std::endl;
        closesocket(gServerSocket); WSACleanup(); finalizeDB(); return 1;
    }
	SOCKADDR_IN cl_addr;
	int addr_size = sizeof(cl_addr);


	g_hiocp = CreateIoCompletionPort(INVALID_HANDLE_VALUE, 0, 0, 0);
	CreateIoCompletionPort(reinterpret_cast<HANDLE>(gServerSocket), g_hiocp, 9999, 0);
	gCliSocket = WSASocket(AF_INET, SOCK_STREAM, 0, NULL, 0, WSA_FLAG_OVERLAPPED);
	gOverExp._compType = OP_ACCEPT;
	AcceptEx(gServerSocket, gCliSocket, gOverExp._sendBuf, 0, addr_size + 16, addr_size + 16, 0, &gOverExp._over);

	vector <thread> worker_threads;
	int num_threads = 4; // Bound contenders for the serialized world transaction.
#ifdef GMSEV_ISOLATED_GUI_SERVER
    char workerSetting[8]{};
    if (GetEnvironmentVariableA("GMSEV_GUI_WORKERS", workerSetting, sizeof workerSetting) > 0) {
        const int requested = atoi(workerSetting);
        if (requested == 4 || requested == 8 || requested == 16 || requested == 24 || requested == 48)
            num_threads = requested;
    }
    cout << "[GUI] workers=" << num_threads << endl;
#endif
#ifdef GMSEV_MASS_METRICS
    char legacy[2]{};
    if (GetEnvironmentVariableA("GMSEV_LEGACY_WORKERS",legacy,sizeof legacy)==1 && legacy[0]=='1')
        num_threads = std::thread::hardware_concurrency()*2;
    cout << "[MASS] workers=" << num_threads << endl;
#endif

	for (int i = 0; i < num_threads; ++i)
		worker_threads.emplace_back(workerThread, g_hiocp);

	for (int i = 0; i < TIMER_THREAD_COUNT; ++i)
		std::thread(doTimer, i).detach();

#ifdef GMSEV_ISOLATED_GUI_SERVER
    HANDLE ready=CreateEventW(nullptr,TRUE,TRUE,isolated_gui_load::readyEvent);
    if(!ready || GetLastError()==ERROR_ALREADY_EXISTS) std::exit(1);
    std::cout << "[READY] Isolated IOCP server, no ODBC, port " << isolated_gui_load::port << std::endl;
#else
    std::cout << "[READY] Server ready. Login is available on port " << GAME_PORT << std::endl;
#endif
	for (auto& th : worker_threads)
		th.join();

	closesocket(gServerSocket);
	WSACleanup();
    return 0;
}
