#include "pch.h"
#include "CoreGlobal.h"
#include "GameSession.h"
#include "Game/RoomManager.h"
#include "../ServerCore/IocpCore.h"
#include "../ServerCore/Service.h"
#include "../ServerCore/NetAddress.h"

static constexpr uint16 LISTEN_PORT    = 7777;
static constexpr int32  WORKER_THREADS = 4;

int main() {
    WSADATA wsaData;
    ASSERT_CRASH(::WSAStartup(MAKEWORD(2, 2), &wsaData) == 0);

    CoreGlobal global;

    auto iocp    = make_shared<IocpCore>();
    auto service = make_shared<Service>(
        ServiceType::Server,
        NetAddress(L"0.0.0.0", LISTEN_PORT),
        iocp,
        []() -> shared_ptr<Session> { return make_shared<GameSession>(); }
    );

    ASSERT_CRASH(service->Start());
    LOG_INFO("Mad Bomb Server listening on port " << LISTEN_PORT);

    // Timer thread: check turn timeouts every 5 seconds
    thread([]{
        while (true) {
            this_thread::sleep_for(chrono::seconds(5));
            GRoomManager->TickAll();
        }
    }).detach();

    vector<thread> workers;
    workers.reserve(WORKER_THREADS);
    for (int32 i = 0; i < WORKER_THREADS; i++) {
        workers.emplace_back([&iocp]() {
            while (true) iocp->Dispatch();
        });
    }

    for (auto& t : workers) t.join();

    ::WSACleanup();
    return 0;
}
