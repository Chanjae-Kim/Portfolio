#pragma once
#include "IoContext.h"
#include <atomic>
#include <cstdint>
#include <deque>
#include <mutex>
#include <string>
#include <vector>

class SessionManager;
class PacketHandler;

class Session : public IocpObject
{
public:
    Session(SOCKET sock, uint64_t id, SessionManager& manager, const PacketHandler& handler);
    ~Session() override;

    HANDLE GetHandle() const override { return reinterpret_cast<HANDLE>(m_sock); }
    void OnCompleted(IoContext* ctx, DWORD bytes, bool success) override;

    void StartRecv() { PostRecv(); }
    void Send(uint16_t packetId, const void* body, uint16_t len);
    void Disconnect(const char* reason);

    uint64_t Id() const { return m_id; }
    const std::string& Address() const { return m_address; }

private:
    void PostRecv();
    void OnRecv(DWORD bytes);
    bool ProcessPackets();

    bool PostSendLocked();   // m_sendLock을 잡은 상태에서만 호출
    bool IssueSendLocked();
    void OnSend(DWORD bytes, bool success);

    std::shared_ptr<Session> Self();

    SOCKET m_sock;
    uint64_t m_id;
    std::string m_address;
    std::atomic<bool> m_connected{ true };

    SessionManager& m_manager;
    const PacketHandler& m_handler;

    // 수신: 세션당 WSARecv는 항상 하나만 걸려 있으므로 락이 필요 없다.
    IoContext m_recvCtx{ IoType::Recv };
    std::vector<char> m_recvBuf;
    size_t m_recvLen = 0;

    // 송신: 여러 스레드에서 Send를 부르므로 큐와 상태를 락으로 보호한다.
    IoContext m_sendCtx{ IoType::Send };
    std::mutex m_sendLock;
    std::deque<std::vector<char>> m_sendQueue;
    std::vector<char> m_sending;
    bool m_sendPending = false;
};
