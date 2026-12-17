#pragma once
#include "IoContext.h"
#include <mswsock.h>
#include <atomic>
#include <cstdint>
#include <vector>

class IocpCore;
class SessionManager;
class PacketHandler;

// AcceptEx로 미리 여러 개의 accept를 걸어 두고, 완료되면 세션을 만들어 넘긴다.
class Listener : public IocpObject
{
public:
    Listener(IocpCore& core, SessionManager& manager, const PacketHandler& handler);
    ~Listener() override;

    bool Start(uint16_t port, int pendingAccepts);
    void Close();

    HANDLE GetHandle() const override { return reinterpret_cast<HANDLE>(m_sock); }
    void OnCompleted(IoContext* ctx, DWORD bytes, bool success) override;

private:
    struct AcceptContext : public IoContext
    {
        AcceptContext() : IoContext(IoType::Accept) {}

        SOCKET client = INVALID_SOCKET;
        char addrBuf[(sizeof(sockaddr_in) + 16) * 2] = {};
    };

    bool LoadAcceptEx();
    void PostAccept(AcceptContext* ctx);
    void OnAccept(AcceptContext* ctx);

    IocpCore& m_core;
    SessionManager& m_manager;
    const PacketHandler& m_handler;

    SOCKET m_sock = INVALID_SOCKET;
    LPFN_ACCEPTEX m_acceptEx = nullptr;
    std::atomic<bool> m_listening{ false };
    std::vector<std::unique_ptr<AcceptContext>> m_contexts;
};
