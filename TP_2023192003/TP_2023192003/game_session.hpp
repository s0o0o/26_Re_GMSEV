#pragma once

#include "iocp_operation.hpp"
#include "game_object.hpp"
#include "monster_state.hpp"
#include "world_state.hpp"
#include <mutex>
#include <atomic>
#include <unordered_set>
#include <memory>

// Pending I/O owns this connection through its operation, independently of registry ID reuse.
// Gameplay and AI data remain in this transitional aggregate.
class GAMESESSION : public std::enable_shared_from_this<GAMESESSION> {
public:
    inline static std::atomic<std::uint64_t> nextConnectionId{1};
    const std::uint64_t connectionId=nextConnectionId.fetch_add(1);
    // NPCs and complete packets never need a fragment buffer. OS I/O owns separate storage.
    std::unique_ptr<char[]> fragment;
    char* fragmentBuffer() {
        if(!fragment) fragment=std::make_unique<char[]>(BUF_SIZE);
        return fragment.get();
    }
    SOCKET _socket = INVALID_SOCKET;
    std::atomic<STATE> _state{ST_FREE};
    std::mutex transportMutex;
    std::recursive_mutex completionMutex;
    std::atomic<bool> recvPending{false};
    int _prevRemainData = 0;
    int _userInputId = 0;
    std::atomic<bool> transportFailed{false};
    std::atomic<bool> disconnectStarted{false};
    std::unordered_set<int> _viewList;
    std::mutex _vlL;

    GameObjectState object;
    MonsterState monster;
    world_travel::Journal travel;
    wardrobe::Journal wardrobe;
    std::uint64_t nextChatAt=0; // WorldStateLock protects per-connection rate limit.

    GAMESESSION() = default;
    GameObjectState snapshotObject() const { WorldStateLock lock; return object; }

	bool registerRecv();
	void registerSend(void*);
    void closeTransport();

	void sendSessionLoginPacket();
	void sendSessioLoginOkPacket();
	void sendMovePacket(int, std::uint32_t moveTime = 0);
	void sendAddPlayerPacket(int);
	void sendRemoveSessionPacket(int);
	void sendChatPacket(int, const char*);
	void sendAttackPacket_PtoN(int, int);		// PlayertoMon
	void sendAttackPacket_NtoP(int);		// MontoPlayer
	void sendMonsterDiePacket(int);
    void sendCombatUpdate(int attacker,int seeds,int target,int hp);
    void sendAttackFeedback(AttackFeedback reason);
	void sendMonsterNearPacket(nearMonsterInfo*, int);
	void sendMapInfo(int, int, int);
    void sendMapInfo(int,world_regions::Position);
	void sendStatChange(int);

	// sector
    // Old coordinate arguments are ignored; the index derives membership from position.
	void updateSector(short, short);
	std::unordered_set<int> getNearBySessions();
};
