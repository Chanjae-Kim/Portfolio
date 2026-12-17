#pragma once
#include "IoContext.h"
#include <thread>
#include <vector>

// 완료 포트와 워커 스레드만 담당한다.
// 패킷이나 세션은 전혀 모르고, 완료된 I/O를 주인(IocpObject)에게 넘겨주기만 한다.
class IocpCore
{
public:
    IocpCore();
    ~IocpCore();

    IocpCore(const IocpCore&) = delete;
    IocpCore& operator=(const IocpCore&) = delete;

    bool Register(IocpObject* obj);
    void Start(int workerCount);
    void Stop();

private:
    void WorkerLoop();

    HANDLE m_iocp = nullptr;
    std::vector<std::thread> m_workers;
};
