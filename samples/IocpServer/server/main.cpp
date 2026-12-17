#include "CrashDump.h"
#include "Handlers.h"
#include "IocpCore.h"
#include "Listener.h"
#include "Log.h"
#include "PacketHandler.h"
#include "SessionManager.h"
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>

int main(int argc, char* argv[])
{
    uint16_t port = 7777;
    if (argc > 1)
        port = static_cast<uint16_t>(atoi(argv[1]));

    int workers = static_cast<int>(std::thread::hardware_concurrency());
    if (workers < 2)
        workers = 2;

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        LogError("WSAStartup failed");
        return 1;
    }

    CrashDump::Install(L"IocpServer");

    IocpCore core;
    SessionManager manager;
    PacketHandler handler;
    RegisterHandlers(handler, manager);

    auto listener = std::make_shared<Listener>(core, manager, handler);
    if (!listener->Start(port, 16))
    {
        WSACleanup();
        return 1;
    }

    core.Start(workers);

    LogInfo("commands: stat / crash / quit");
    std::string cmd;
    while (std::getline(std::cin, cmd))
    {
        if (cmd == "quit" || cmd == "q")
            break;

        if (cmd == "stat")
            LogInfo("sessions: %zu", manager.Count());

        if (cmd == "crash")
        {
            // 덤프 생성 확인용
            int* p = nullptr;
            *p = 1;
        }
    }

    listener->Close();
    manager.DisconnectAll();

    // 취소된 I/O의 완료 통지가 처리될 시간을 준다.
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    core.Stop();

    WSACleanup();
    return 0;
}
