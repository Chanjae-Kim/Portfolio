#include "Session.h"
#include "Log.h"
#include "PacketHandler.h"
#include "SessionManager.h"
#include "../common/Packet.h"
#include <ws2tcpip.h>
#include <cstring>

namespace
{
    constexpr size_t RECV_BUF_SIZE = MAX_PACKET_SIZE * 4;
}

Session::Session(SOCKET sock, uint64_t id, SessionManager& manager, const PacketHandler& handler)
    : m_sock(sock), m_id(id), m_manager(manager), m_handler(handler), m_recvBuf(RECV_BUF_SIZE)
{
    sockaddr_in addr{};
    int addrLen = sizeof(addr);
    if (getpeername(m_sock, reinterpret_cast<sockaddr*>(&addr), &addrLen) == 0)
    {
        char ip[INET_ADDRSTRLEN] = {};
        inet_ntop(AF_INET, &addr.sin_addr, ip, sizeof(ip));
        m_address = std::string(ip) + ":" + std::to_string(ntohs(addr.sin_port));
    }
}

Session::~Session()
{
    // 걸려 있는 I/O가 모두 끝나야 소멸자가 불린다. 소켓은 여기서만 닫는다.
    // Disconnect에서 바로 닫으면, 같은 핸들 값이 새 연결에 재사용되는 사고가 날 수 있다.
    closesocket(m_sock);
}

std::shared_ptr<Session> Session::Self()
{
    return std::static_pointer_cast<Session>(shared_from_this());
}

void Session::OnCompleted(IoContext* ctx, DWORD bytes, bool success)
{
    switch (ctx->type)
    {
    case IoType::Recv:
        if (!success || bytes == 0)
            Disconnect(success ? "closed by peer" : "recv failed");
        else
            OnRecv(bytes);
        break;

    case IoType::Send:
        OnSend(bytes, success);
        break;

    default:
        LogError("[Session %llu] unexpected io type", m_id);
        break;
    }
}

void Session::Disconnect(const char* reason)
{
    if (!m_connected.exchange(false))
        return;

    LogInfo("[Session %llu] disconnect (%s)", m_id, reason);

    // 걸려 있는 recv/send를 취소하면 실패로 완료되면서 참조가 풀린다.
    CancelIoEx(GetHandle(), nullptr);
    m_manager.Remove(m_id);
}

// ---------------------------------------------------------------- recv

void Session::PostRecv()
{
    if (!m_connected)
        return;

    if (m_recvLen >= m_recvBuf.size())
    {
        Disconnect("recv buffer full");
        return;
    }

    WSABUF buf;
    buf.buf = m_recvBuf.data() + m_recvLen;
    buf.len = static_cast<ULONG>(m_recvBuf.size() - m_recvLen);
    DWORD flags = 0;

    m_recvCtx.Reset();
    m_recvCtx.owner = shared_from_this();

    if (WSARecv(m_sock, &buf, 1, nullptr, &flags, &m_recvCtx, nullptr) == SOCKET_ERROR)
    {
        int err = WSAGetLastError();
        if (err != WSA_IO_PENDING)
        {
            m_recvCtx.owner.reset();
            LogError("[Session %llu] WSARecv error %d", m_id, err);
            Disconnect("WSARecv failed");
            return;
        }
    }

    // 걸어 두는 사이에 다른 스레드가 Disconnect 했다면 방금 건 recv도 취소한다.
    if (!m_connected)
        CancelIoEx(GetHandle(), &m_recvCtx);
}

void Session::OnRecv(DWORD bytes)
{
    m_recvLen += bytes;

    if (!ProcessPackets())
    {
        Disconnect("invalid packet");
        return;
    }

    PostRecv();
}

// TCP는 경계가 없어서 패킷이 쪼개져 오거나 여러 개가 붙어서 온다.
// 헤더의 size만큼 다 모인 패킷만 처리하고, 남은 조각은 버퍼 앞으로 당겨 둔다.
bool Session::ProcessPackets()
{
    size_t offset = 0;
    auto self = Self();

    while (m_recvLen - offset >= HEADER_SIZE)
    {
        PacketHeader header;
        memcpy(&header, m_recvBuf.data() + offset, HEADER_SIZE);

        if (header.size < HEADER_SIZE || header.size > MAX_PACKET_SIZE)
        {
            LogError("[Session %llu] bad packet size %u", m_id, header.size);
            return false;
        }

        if (m_recvLen - offset < header.size)
            break;

        const char* body = m_recvBuf.data() + offset + HEADER_SIZE;
        uint16_t bodyLen = static_cast<uint16_t>(header.size - HEADER_SIZE);

        if (!m_handler.Dispatch(self, header.id, body, bodyLen))
            LogError("[Session %llu] unknown packet id %u", m_id, header.id);

        offset += header.size;
    }

    if (offset > 0)
    {
        m_recvLen -= offset;
        if (m_recvLen > 0)
            memmove(m_recvBuf.data(), m_recvBuf.data() + offset, m_recvLen);
    }
    return true;
}

// ---------------------------------------------------------------- send

void Session::Send(uint16_t packetId, const void* body, uint16_t len)
{
    if (!m_connected)
        return;

    if (HEADER_SIZE + len > MAX_PACKET_SIZE)
    {
        LogError("[Session %llu] send packet too big (%u)", m_id, len);
        return;
    }

    std::vector<char> packet(HEADER_SIZE + len);
    PacketHeader header{ static_cast<uint16_t>(packet.size()), packetId };
    memcpy(packet.data(), &header, HEADER_SIZE);
    if (len > 0)
        memcpy(packet.data() + HEADER_SIZE, body, len);

    bool ok = true;
    {
        std::lock_guard<std::mutex> lock(m_sendLock);
        m_sendQueue.push_back(std::move(packet));

        // 이미 보내는 중이면 큐에만 넣고, 완료 통지에서 이어서 보낸다.
        if (!m_sendPending)
            ok = PostSendLocked();
    }

    // Disconnect는 SessionManager 락을 잡으므로 세션 락을 푼 뒤에 부른다.
    if (!ok)
        Disconnect("WSASend failed");
}

// 큐에 쌓인 패킷을 한 버퍼로 모아 WSASend 한 번으로 보낸다.
bool Session::PostSendLocked()
{
    if (m_sendQueue.empty() || !m_connected)
    {
        m_sendPending = false;
        return true;
    }

    m_sending.clear();
    while (!m_sendQueue.empty())
    {
        auto& p = m_sendQueue.front();
        m_sending.insert(m_sending.end(), p.begin(), p.end());
        m_sendQueue.pop_front();
    }

    return IssueSendLocked();
}

bool Session::IssueSendLocked()
{
    WSABUF buf;
    buf.buf = m_sending.data();
    buf.len = static_cast<ULONG>(m_sending.size());

    m_sendCtx.Reset();
    m_sendCtx.owner = shared_from_this();
    m_sendPending = true;

    if (WSASend(m_sock, &buf, 1, nullptr, 0, &m_sendCtx, nullptr) == SOCKET_ERROR)
    {
        int err = WSAGetLastError();
        if (err != WSA_IO_PENDING)
        {
            m_sendCtx.owner.reset();
            m_sendPending = false;
            LogError("[Session %llu] WSASend error %d", m_id, err);
            return false;
        }
    }

    if (!m_connected)
        CancelIoEx(GetHandle(), &m_sendCtx);

    return true;
}

void Session::OnSend(DWORD bytes, bool success)
{
    if (!success || bytes == 0)
    {
        Disconnect("send failed");
        return;
    }

    bool ok = true;
    {
        std::lock_guard<std::mutex> lock(m_sendLock);

        if (bytes < m_sending.size())
        {
            // 일부만 나간 경우 남은 부분을 다시 보낸다.
            m_sending.erase(m_sending.begin(), m_sending.begin() + bytes);
            ok = IssueSendLocked();
        }
        else
        {
            m_sendPending = false;
            ok = PostSendLocked();
        }
    }

    if (!ok)
        Disconnect("WSASend failed");
}
