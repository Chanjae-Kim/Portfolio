#include "IocpCore.h"
#include "Log.h"

namespace
{
    // 워커 종료 신호. 실제 I/O에는 completion key를 쓰지 않으므로 겹치지 않는다.
    constexpr ULONG_PTR SHUTDOWN_KEY = 1;
}

IocpCore::IocpCore()
{
    m_iocp = CreateIoCompletionPort(INVALID_HANDLE_VALUE, nullptr, 0, 0);
    if (m_iocp == nullptr)
        LogError("CreateIoCompletionPort failed: %lu", GetLastError());
}

IocpCore::~IocpCore()
{
    Stop();
    if (m_iocp)
        CloseHandle(m_iocp);
}

bool IocpCore::Register(IocpObject* obj)
{
    HANDLE h = CreateIoCompletionPort(obj->GetHandle(), m_iocp, 0, 0);
    if (h == nullptr)
    {
        LogError("Register to IOCP failed: %lu", GetLastError());
        return false;
    }
    return true;
}

void IocpCore::Start(int workerCount)
{
    for (int i = 0; i < workerCount; ++i)
        m_workers.emplace_back(&IocpCore::WorkerLoop, this);

    LogInfo("IOCP workers started: %d", workerCount);
}

void IocpCore::Stop()
{
    if (m_workers.empty())
        return;

    for (size_t i = 0; i < m_workers.size(); ++i)
        PostQueuedCompletionStatus(m_iocp, 0, SHUTDOWN_KEY, nullptr);

    for (auto& t : m_workers)
        t.join();

    m_workers.clear();
    LogInfo("IOCP workers stopped");
}

void IocpCore::WorkerLoop()
{
    while (true)
    {
        DWORD bytes = 0;
        ULONG_PTR key = 0;
        OVERLAPPED* ov = nullptr;

        BOOL ok = GetQueuedCompletionStatus(m_iocp, &bytes, &key, &ov, INFINITE);

        if (ov == nullptr)
        {
            if (key == SHUTDOWN_KEY)
                break;

            LogError("GetQueuedCompletionStatus failed: %lu", GetLastError());
            continue;
        }

        auto* ctx = static_cast<IoContext*>(ov);

        // 참조를 먼저 꺼내 둔다. 주인이 같은 ctx로 다음 I/O를 걸면 owner를 다시 채운다.
        std::shared_ptr<IocpObject> owner = std::move(ctx->owner);
        if (owner)
            owner->OnCompleted(ctx, bytes, ok != FALSE);
    }
}
