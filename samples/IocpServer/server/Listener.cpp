#include "Listener.h"
#include "IocpCore.h"
#include "Log.h"
#include "Session.h"
#include "SessionManager.h"

Listener::Listener(IocpCore& core, SessionManager& manager, const PacketHandler& handler)
    : m_core(core), m_manager(manager), m_handler(handler)
{
}

Listener::~Listener()
{
    Close();
}

bool Listener::Start(uint16_t port, int pendingAccepts)
{
    m_sock = WSASocketW(AF_INET, SOCK_STREAM, IPPROTO_TCP, nullptr, 0, WSA_FLAG_OVERLAPPED);
    if (m_sock == INVALID_SOCKET)
    {
        LogError("listen socket create failed: %d", WSAGetLastError());
        return false;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);

    if (bind(m_sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR ||
        listen(m_sock, SOMAXCONN) == SOCKET_ERROR)
    {
        LogError("bind/listen failed: %d", WSAGetLastError());
        return false;
    }

    if (!LoadAcceptEx() || !m_core.Register(this))
        return false;

    m_listening = true;

    for (int i = 0; i < pendingAccepts; ++i)
    {
        m_contexts.push_back(std::make_unique<AcceptContext>());
        PostAccept(m_contexts.back().get());
    }

    LogInfo("listening on port %u (pending accepts: %d)", port, pendingAccepts);
    return true;
}

void Listener::Close()
{
    if (!m_listening.exchange(false))
        return;

    // 리슨 소켓을 닫으면 걸려 있던 AcceptEx가 모두 실패로 완료된다.
    closesocket(m_sock);
    m_sock = INVALID_SOCKET;
}

bool Listener::LoadAcceptEx()
{
    GUID guid = WSAID_ACCEPTEX;
    DWORD bytes = 0;

    if (WSAIoctl(m_sock, SIO_GET_EXTENSION_FUNCTION_POINTER, &guid, sizeof(guid),
                 &m_acceptEx, sizeof(m_acceptEx), &bytes, nullptr, nullptr) == SOCKET_ERROR)
    {
        LogError("load AcceptEx failed: %d", WSAGetLastError());
        return false;
    }
    return true;
}

void Listener::PostAccept(AcceptContext* ctx)
{
    if (!m_listening)
        return;

    ctx->client = WSASocketW(AF_INET, SOCK_STREAM, IPPROTO_TCP, nullptr, 0, WSA_FLAG_OVERLAPPED);
    if (ctx->client == INVALID_SOCKET)
    {
        LogError("accept socket create failed: %d", WSAGetLastError());
        return;
    }

    ctx->Reset();
    ctx->owner = shared_from_this();

    DWORD received = 0;
    const DWORD addrLen = sizeof(sockaddr_in) + 16;

    if (!m_acceptEx(m_sock, ctx->client, ctx->addrBuf, 0, addrLen, addrLen, &received, ctx))
    {
        int err = WSAGetLastError();
        if (err != ERROR_IO_PENDING)
        {
            LogError("AcceptEx failed: %d", err);
            ctx->owner.reset();
            closesocket(ctx->client);
            ctx->client = INVALID_SOCKET;
        }
    }
}

void Listener::OnCompleted(IoContext* ctx, DWORD /*bytes*/, bool success)
{
    auto* acceptCtx = static_cast<AcceptContext*>(ctx);

    if (success)
        OnAccept(acceptCtx);
    else if (acceptCtx->client != INVALID_SOCKET)
    {
        closesocket(acceptCtx->client);
        acceptCtx->client = INVALID_SOCKET;
    }

    // 리슨 중이면 같은 컨텍스트로 다음 accept를 건다.
    PostAccept(acceptCtx);
}

void Listener::OnAccept(AcceptContext* ctx)
{
    SOCKET client = ctx->client;
    ctx->client = INVALID_SOCKET;

    // AcceptEx로 받은 소켓은 이걸 해 줘야 getpeername 등이 정상 동작한다.
    setsockopt(client, SOL_SOCKET, SO_UPDATE_ACCEPT_CONTEXT,
               reinterpret_cast<const char*>(&m_sock), sizeof(m_sock));

    auto session = std::make_shared<Session>(client, m_manager.NextId(), m_manager, m_handler);

    if (!m_core.Register(session.get()))
        return; // session 소멸자에서 소켓을 닫는다

    m_manager.Add(session);
    LogInfo("[Session %llu] connected from %s (total %zu)",
            session->Id(), session->Address().c_str(), m_manager.Count());

    session->StartRecv();
}
