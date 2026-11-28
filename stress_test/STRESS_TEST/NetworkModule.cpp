#define _WINSOCK_DEPRECATED_NO_WARNINGS

#include <WinSock2.h>
#include <winsock.h>
#include <Windows.h>
#include <iostream>
#include <thread>
#include <vector>
#include <unordered_set>
#include <mutex>
#include <atomic>
#include <chrono>
#include <queue>
#include <array>
#include <memory>
#include <cstdlib>
#include "NetworkModule.h"
#include "load_test_config.hpp"
#include "gui_load_options.hpp"

using namespace std;
using namespace chrono;

extern HWND		hWnd;

const static int MAX_TEST = 10000;
const static int MAX_CLIENTS = MAX_TEST * 2;
const static int INVALID_ID = -1;
const static int MAX_PACKET_SIZE = 255;

#pragma comment (lib, "ws2_32.lib")

#include "..\..\shared\protocol.hpp"

HANDLE g_hiocp;

enum OPTYPE { OP_SEND, OP_RECV, OP_DO_MOVE };

high_resolution_clock::time_point last_connect_time;

struct OverlappedEx {
	WSAOVERLAPPED over;
	WSABUF wsabuf;
	unsigned char IOCP_buf[BUF_SIZE];
	OPTYPE event_type;
	int event_target;
};

struct CLIENT {
	int id;
    world_regions::Position position{world_regions::Id::Clubhouse,0,0};
	atomic_bool connected; bool receivedInfo=false, moved=false;
	atomic_bool socketOpen{false};

	SOCKET client_socket;
	OverlappedEx recv_over;
	unsigned char packet_buf[MAX_PACKET_SIZE];
	int prev_packet_data;
	int curr_packet_size;
	high_resolution_clock::time_point last_move_time;
};

array<int, MAX_CLIENTS> client_map;
array<CLIENT, MAX_CLIENTS> g_clients;
atomic_int num_connections;
atomic_int client_to_close;
atomic_int active_clients;
atomic_int accepted_logins{0}, rejected_logins{0}, closed_sockets{0}, transport_errors{0};
int attempt_limit = DEFAULT_LOAD_TEST_ATTEMPTS;
static bool isolatedLoad=false;
static int peakActiveClients=0;
bool IsIsolatedGuiLoad(){return isolatedLoad;}
int account_start=0;
std::recursive_mutex stateMutex;
std::atomic<bool> running{true},runFinished{false},runPassed{false};
std::atomic<int> pendingIo{0},moved_clients{0};
bool networkInitialized=false;
bool NetworkRunFinished() { return runFinished.load(); }

LoadTestStats GetLoadTestStats() {
    std::lock_guard<std::recursive_mutex> state(stateMutex);
    return {num_connections.load(), attempt_limit, accepted_logins.load(),
        rejected_logins.load(), closed_sockets.load(), transport_errors.load()};
}

atomic_int global_delay{0};				// ms단위, 1000이 넘으면 클라이언트 증가 종료

vector <thread*> worker_threads;
thread test_thread;

float point_cloud[MAX_TEST * 2];

// 나중에 NPC까지 추가 확장 용
struct ALIEN {
	int id;
	int x, y;
	int visible_count;
};

void error_display(const char* msg, int err_no)
{
	WCHAR* lpMsgBuf;
	FormatMessage(
		FORMAT_MESSAGE_ALLOCATE_BUFFER |
		FORMAT_MESSAGE_FROM_SYSTEM,
		NULL, err_no,
		MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
		(LPTSTR)&lpMsgBuf, 0, NULL);
	std::cout << msg;
	std::wcout << L"에러" << lpMsgBuf << std::endl;

	MessageBox(hWnd, lpMsgBuf, L"ERROR", 0);
	LocalFree(lpMsgBuf);
	// DisconnectClient(client_id); delete over;
}

void DisconnectClient(int ci)
{
    std::lock_guard<std::recursive_mutex> state(stateMutex);
    if (ci < 0 || ci >= MAX_CLIENTS) return;
    if (g_clients[ci].connected.exchange(false)) --active_clients;
    const int id=g_clients[ci].id;
    if(id>=0 && id<MAX_CLIENTS && client_map[id]==ci) client_map[id]=-1;
    g_clients[ci].receivedInfo=false;
    if (g_clients[ci].socketOpen.exchange(false)) { ++closed_sockets; closesocket(g_clients[ci].client_socket); }
}

// A handled completion must never be inspected again by the worker.
bool HandleFailedCompletion(BOOL ok, DWORD bytes, int ci, OverlappedEx* over)
{
    if (!over) return true;
    if (ci < 0 || ci >= MAX_CLIENTS || !ok || bytes == 0) {
        if (!ok && running) ++transport_errors;
        DisconnectClient(ci);
        if (over->event_type == OP_SEND || over->event_type == OP_DO_MOVE) delete over;
        return true;
    }
    return false;
}
void SendPacket(int cl, void* packet)
{
    std::lock_guard<std::recursive_mutex> state(stateMutex);
    if(!running || cl<0 || cl>=MAX_CLIENTS || !g_clients[cl].socketOpen) return;
	int psize = reinterpret_cast<unsigned char*>(packet)[0];
	int ptype = reinterpret_cast<unsigned char*>(packet)[1];
	OverlappedEx* over = new OverlappedEx;
	over->event_type = OP_SEND;
	memcpy(over->IOCP_buf, packet, psize);
	ZeroMemory(&over->over, sizeof(over->over));
	over->wsabuf.buf = reinterpret_cast<CHAR*>(over->IOCP_buf);
	over->wsabuf.len = psize;
	++pendingIo; int ret = WSASend(g_clients[cl].client_socket, &over->wsabuf, 1, NULL, 0,
		&over->over, NULL);
	if (0 != ret) {
		int err_no = WSAGetLastError();
		if (WSA_IO_PENDING != err_no) {
            delete over; --pendingIo;
            ++transport_errors;
            DisconnectClient(cl);
        }
	}
	// std::cout << "Send Packet [" << ptype << "] To Client : " << cl << std::endl;
}

// Native region/local state, no legacy packet adapter.
void ProcessPacket(int ci, unsigned char packet[])
{
    std::lock_guard<std::recursive_mutex> state(stateMutex); if(!is_valid_server_packet(packet,packet[0])) { DisconnectClient(ci); return; }
	switch (packet[1]) {
	case S2C_P_MOVE: {
		sc_packet_move* move_packet = reinterpret_cast<sc_packet_move*>(packet);
		if (move_packet->id >= 0 && move_packet->id < MAX_CLIENTS) {
			int my_id = client_map[move_packet->id];
			if (ci == my_id && g_clients[ci].id==move_packet->id) {
				g_clients[my_id].position={static_cast<world_regions::Id>(move_packet->region),move_packet->x,move_packet->y};
			}
			if (ci == my_id) { if(!g_clients[ci].moved && move_packet->move_time) { g_clients[ci].moved=true; ++moved_clients; }
				if (0 != move_packet->move_time) {
					const auto now = static_cast<std::uint32_t>(duration_cast<milliseconds>(high_resolution_clock::now().time_since_epoch()).count());
                    const auto d_ms = static_cast<std::int64_t>(static_cast<std::uint32_t>(now - move_packet->move_time));

					if (global_delay < d_ms) global_delay++;
					else if (global_delay > d_ms) global_delay--;
				}
			}
		}
	}
					   break;
	case S2C_P_LOGIN_FAIL:
        ++rejected_logins;
        std::cout << "[LOAD] Login rejected for client " << ci << std::endl;
        DisconnectClient(ci);
        break;
    case S2C_P_ATTACK_PtoN: break;
	case S2C_P_ENTER: break;
	case S2C_P_LEAVE: break;
	case S2C_P_AVATAR_LOGIN_OK: {
        const auto* ok=reinterpret_cast<const sc_packet_avatar_login_ok*>(packet);
        if(!g_clients[ci].socketOpen || !g_clients[ci].receivedInfo || ok->id!=g_clients[ci].id) { DisconnectClient(ci); break; }
        if(!g_clients[ci].connected.exchange(true)) {
            const int connected=++active_clients;
            ++accepted_logins;
            if(isolatedLoad && connected>peakActiveClients){
                peakActiveClients=connected;
                std::cout<<"[GUI_PEAK] active="<<connected<<" ms="<<GetTickCount64()<<std::endl;
            }
        }
        break;
    }
	case S2C_P_APPEARANCE_RESULT: break;
    case S2C_P_APPEARANCE_CHANGE: break;
    case S2C_P_TRAVEL_RESULT: break;
	case S2C_P_MAPINFO: break;
	case S2C_P_MONSTER_NEAR: break;
	case S2C_P_CHAT: break;
	case S2C_P_STAT_CHANGE: break;
	case S2C_P_MONSTER_DIE: break;
	case S2C_P_AVATAR_INFO:
	{

		sc_packet_avatar_info* login_packet = reinterpret_cast<sc_packet_avatar_info*>(packet);
		if (login_packet->id < 0 || login_packet->id >= MAX_CLIENTS) { DisconnectClient(ci); break; }
        if (!g_clients[ci].socketOpen) break; if(client_map[login_packet->id]!=-1 && client_map[login_packet->id]!=ci) { DisconnectClient(ci); break; }
        g_clients[ci].receivedInfo=true;
		int my_id = ci;
		client_map[login_packet->id] = my_id;
		g_clients[my_id].id = login_packet->id;
		g_clients[my_id].position={static_cast<world_regions::Id>(login_packet->region),login_packet->x,login_packet->y};
	}
	break;
	default: std::cout << "[LOAD] Unsupported packet type " << int(packet[1]) << std::endl; DisconnectClient(ci); break;
	}
}

void Worker_Thread()
{
	while (true) {
		DWORD io_size = 0;
		unsigned long long ci = 0;
		OverlappedEx* over = nullptr;
		BOOL ret = GetQueuedCompletionStatus(g_hiocp, &io_size, &ci,
			reinterpret_cast<LPWSAOVERLAPPED*>(&over), INFINITE);
		// std::cout << "GQCS :";
		int client_id = static_cast<int>(ci);
        if(!over && !running) return;
        std::lock_guard<std::recursive_mutex> state(stateMutex);
        if(over && (over->event_type==OP_RECV || over->event_type==OP_SEND)) --pendingIo;
        if (HandleFailedCompletion(ret, io_size, client_id, over)) continue;
		if (OP_RECV == over->event_type) {
			//std::cout << "RECV from Client :" << ci;
			//std::cout << "  IO_SIZE : " << io_size << std::endl;
			unsigned char* buf = g_clients[ci].recv_over.IOCP_buf;
			unsigned psize = g_clients[ci].curr_packet_size;
			unsigned pr_size = g_clients[ci].prev_packet_data;
			bool invalidPacket = false;
			while (io_size > 0) {
				if (0 == psize) {
					psize = buf[0];
					if (psize < PACKET_HEADER_SIZE || psize > MAX_PACKET_SIZE) {
						invalidPacket = true;
						break;
					}
				}
				if (io_size + pr_size >= psize) {
					unsigned char packet[MAX_PACKET_SIZE]{};
					memcpy(packet, g_clients[ci].packet_buf, pr_size);
					memcpy(packet + pr_size, buf, psize - pr_size);
					if (!is_valid_server_packet(packet, psize)) {
						invalidPacket = true;
						break;
					}
					ProcessPacket(static_cast<int>(ci), packet);
					io_size -= psize - pr_size;
					buf += psize - pr_size;
					psize = 0;
					pr_size = 0;
				}
				else {
					memcpy(g_clients[ci].packet_buf + pr_size, buf, io_size);
					pr_size += io_size;
					io_size = 0;
				}
			}
			if (invalidPacket || !running || !g_clients[ci].socketOpen) {
				DisconnectClient(client_id);
				continue;
			}
			g_clients[ci].curr_packet_size = psize;
			g_clients[ci].prev_packet_data = pr_size;
			DWORD recv_flag = 0;
			++pendingIo; int ret = WSARecv(g_clients[ci].client_socket,
				&g_clients[ci].recv_over.wsabuf, 1,
				NULL, &recv_flag, &g_clients[ci].recv_over.over, NULL);
			if (SOCKET_ERROR == ret) {
				int err_no = WSAGetLastError();
				if (err_no != WSA_IO_PENDING)
				{
					--pendingIo; // Immediate receive submission failure has no completion.
					DisconnectClient(client_id);
				}
			}
		}
		else if (OP_SEND == over->event_type) {
			if (io_size != over->wsabuf.len) {
				// std::cout << "Send Incomplete Error!\n";
				DisconnectClient(client_id);
			}
			delete over;
		}
		else if (OP_DO_MOVE == over->event_type) {
			// Not Implemented Yet
			delete over;
		}
		else {
			std::cout << "Unknown GQCS event!\n";
			DisconnectClient(client_id); delete over;
		}
	}
}

constexpr int DELAY_LIMIT = 100;
constexpr int DELAY_LIMIT2 = 150;
constexpr int ACCEPT_DELY = 50;

void Adjust_Number_Of_Client()
{
    std::lock_guard<std::recursive_mutex> state(stateMutex);
    if(!running) return;
	static int delay_multiplier = 1;
	static int max_limit = MAXINT;
	static bool increasing = true;

	if (active_clients >= MAX_TEST) return;
	if (num_connections >= attempt_limit || num_connections >= MAX_CLIENTS) return;

	auto duration = high_resolution_clock::now() - last_connect_time;
	if (ACCEPT_DELY * delay_multiplier > duration_cast<milliseconds>(duration).count()) return;

	int t_delay = global_delay;
	if (!isolatedLoad && DELAY_LIMIT2 < t_delay) {
		if (true == increasing) {
			max_limit = active_clients;
			increasing = false;
		}
		if (100 > active_clients) return;
		if (ACCEPT_DELY * 10 > duration_cast<milliseconds>(duration).count()) return;
		last_connect_time = high_resolution_clock::now();
		DisconnectClient(client_to_close);
		client_to_close++;
		return;
	}
	else
		if (!isolatedLoad && DELAY_LIMIT < t_delay) {
			delay_multiplier = 10;
			return;
		}
	if (max_limit - (max_limit / 20) < active_clients) return;

	increasing = true;
	last_connect_time = high_resolution_clock::now();
	const int ci = num_connections++;
	g_clients[ci].client_socket = WSASocketW(AF_INET, SOCK_STREAM, IPPROTO_TCP, NULL, 0, WSA_FLAG_OVERLAPPED);

    if (g_clients[ci].client_socket == INVALID_SOCKET) { ++transport_errors; return; }
    g_clients[ci].socketOpen = true;
	SOCKADDR_IN ServerAddr;
	ZeroMemory(&ServerAddr, sizeof(SOCKADDR_IN));
	ServerAddr.sin_family = AF_INET;
	ServerAddr.sin_port = htons(isolatedLoad?isolated_gui_load::port:GAME_PORT);
	ServerAddr.sin_addr.s_addr = inet_addr("127.0.0.1");


	int Result = WSAConnect(g_clients[ci].client_socket, (sockaddr*)&ServerAddr, sizeof(ServerAddr), NULL, NULL, NULL, NULL);
	if (0 != Result) {
		++transport_errors; std::cout << "[LOAD] Connect failed: " << WSAGetLastError() << std::endl; DisconnectClient(ci); return;
	}

	g_clients[ci].curr_packet_size = 0;
	g_clients[ci].prev_packet_data = 0;
	ZeroMemory(&g_clients[ci].recv_over, sizeof(g_clients[ci].recv_over));
	g_clients[ci].recv_over.event_type = OP_RECV;
	g_clients[ci].recv_over.wsabuf.buf =
		reinterpret_cast<CHAR*>(g_clients[ci].recv_over.IOCP_buf);
	g_clients[ci].recv_over.wsabuf.len = sizeof(g_clients[ci].recv_over.IOCP_buf);

	DWORD recv_flag = 0;
	if (!CreateIoCompletionPort(reinterpret_cast<HANDLE>(g_clients[ci].client_socket), g_hiocp, ci, 0)) { ++transport_errors; DisconnectClient(ci); return; }

	cs_packet_login l_packet{};

	int temp = ci;
	sprintf_s(l_packet.name, "%d", temp);
	l_packet.size = sizeof(l_packet);
	l_packet.type = C2S_P_LOGIN;
	l_packet.inputId = account_start+ci;
	SendPacket(ci, &l_packet);


	++pendingIo; int ret = WSARecv(g_clients[ci].client_socket, &g_clients[ci].recv_over.wsabuf, 1,
		NULL, &recv_flag, &g_clients[ci].recv_over.over, NULL);
	if (SOCKET_ERROR == ret) {
		int err_no = WSAGetLastError();
		if (err_no != WSA_IO_PENDING)
		{
			--pendingIo; DisconnectClient(ci);
			goto fail_to_connect;
		}
	}
fail_to_connect:
	return;
}

void Test_Thread()
{
    const auto began=high_resolution_clock::now(); auto hold=high_resolution_clock::time_point{};
    while (running) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
		Adjust_Number_Of_Client();
        std::lock_guard<std::recursive_mutex> state(stateMutex);
        const auto now=high_resolution_clock::now();
        if(active_clients==attempt_limit && accepted_logins==attempt_limit && hold==high_resolution_clock::time_point{}) {
            hold=now; std::cout<<"[GUI] HOLD active="<<active_clients<<" seconds=15"<<std::endl;
        }
        if((hold!=high_resolution_clock::time_point{} && now-hold>=15s) || now-began>=(isolatedLoad ? seconds(45+(attempt_limit+19)/20) : 60s)) {
            runPassed=active_clients==attempt_limit && accepted_logins==attempt_limit && rejected_logins==0 && transport_errors==0 && moved_clients==attempt_limit && hold!=high_resolution_clock::time_point{} && now-hold>=15s;
            runFinished=true; return;
        }

		for (int i = 0; i < num_connections; ++i) {
			if (false == g_clients[i].connected) continue;
			if (g_clients[i].last_move_time + 1s > high_resolution_clock::now()) continue;
			g_clients[i].last_move_time = high_resolution_clock::now();
			cs_packet_move my_packet;
			my_packet.size = sizeof(my_packet);
			my_packet.type = C2S_P_MOVE;
			switch (rand() % 4) {
			case 0: my_packet.direction = 0; break;
			case 1: my_packet.direction = 1; break;
			case 2: my_packet.direction = 2; break;
			case 3: my_packet.direction = 3; break;
			}
			my_packet.move_time = static_cast<unsigned>(duration_cast<milliseconds>(high_resolution_clock::now().time_since_epoch()).count());
			SendPacket(i, &my_packet);
		}
	}
}

void InitializeNetwork()
{
    char* configuredLimit = nullptr;
    std::size_t length = 0;
    if (_dupenv_s(&configuredLimit, &length, "GMSEV_LOAD_ATTEMPTS") == 0) {
        attempt_limit = parseLoadTestAttempts(configuredLimit);
    }
    std::free(configuredLimit);
    char* confirmation=nullptr; char* configuredStart=nullptr;
    _dupenv_s(&confirmation,&length,"GMSEV_GUI_CONFIRM"); _dupenv_s(&configuredStart,&length,"GMSEV_GUI_ACCOUNT_START");
    char* isolatedMode=nullptr;
    _dupenv_s(&isolatedMode,&length,"GMSEV_GUI_ISOLATED");
    HANDLE ready=isolatedMode?OpenEventW(SYNCHRONIZE,FALSE,isolated_gui_load::readyEvent):nullptr;
    isolatedLoad=isolatedGuiRange(isolatedMode,ready && WaitForSingleObject(ready,0)==WAIT_OBJECT_0,attempt_limit,account_start);
    if(ready) CloseHandle(ready);
    const bool approved=isolatedMode?isolatedLoad:approvedGuiRange(confirmation,configuredStart,attempt_limit,account_start);
    std::free(isolatedMode);
    std::free(confirmation); std::free(configuredStart);
    if(!approved) { running=false; runFinished=true; std::cerr<<"[GUI] Dedicated approved account range/confirmation required; no connections."<<std::endl; return; }
    running=true; runFinished=false; runPassed=false; pendingIo=0; peakActiveClients=0;
    std::cout << "[LOAD] Attempt limit: " << attempt_limit << std::endl;
	for (auto& cl : g_clients) {
		cl.connected = false;
		cl.id = INVALID_ID;
	}

	for (auto& cl : client_map) cl = -1;
	num_connections = 0;
	last_connect_time = high_resolution_clock::now();

	WSADATA	wsadata;
	WSAStartup(MAKEWORD(2, 2), &wsadata); networkInitialized=true;

	g_hiocp = CreateIoCompletionPort(INVALID_HANDLE_VALUE, 0, NULL, 0);

	for (int i = 0; i < 6; ++i)
		worker_threads.push_back(new std::thread{ Worker_Thread });

	test_thread = thread{ Test_Thread };
}

bool ShutdownNetwork()
{
    std::cout<<"GUI_SHUTDOWN ms="<<GetTickCount64()<<std::endl; running=false;
    if(test_thread.joinable()) test_thread.join();
    { std::lock_guard<std::recursive_mutex> state(stateMutex);
      for(int i=0;i<num_connections;++i) DisconnectClient(i); }
    const auto until=high_resolution_clock::now()+10s;
    while(pendingIo!=0 && high_resolution_clock::now()<until) std::this_thread::sleep_for(10ms);
    const bool drained=pendingIo==0;
    for(std::size_t i=0;i<worker_threads.size();++i) PostQueuedCompletionStatus(g_hiocp,0,0,nullptr);
    for(auto worker : worker_threads) { worker->join(); delete worker; } worker_threads.clear();
    if(drained && g_hiocp) { CloseHandle(g_hiocp); g_hiocp=nullptr; }
    if(drained && networkInitialized) { WSACleanup(); networkInitialized=false; }
    const bool passed=runPassed && drained && transport_errors==0 && rejected_logins==0;
    std::cout<<"GUI_RESULT passed="<<passed<<" attempts="<<num_connections<<" accepted="<<accepted_logins<<" moved="<<moved_clients<<" closed="<<closed_sockets<<" errors="<<transport_errors<<" pending="<<pendingIo<<" drained="<<drained<<std::endl;
    return passed;
}
void Do_Network()
{
	return;
}

void GetPointCloud(int* size, float** points)
{
    std::lock_guard<std::recursive_mutex> state(stateMutex);
	int index = 0;
	for (int i = 0; i < num_connections; ++i)
		if (true == g_clients[i].connected) {
			point_cloud[index * 2] = static_cast<float>(g_clients[i].position.x);
			point_cloud[index * 2 + 1] = static_cast<float>(g_clients[i].position.y);
			index++;
		}

	*size = index;
	*points = point_cloud;
}

