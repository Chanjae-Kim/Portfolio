#include "SessionManager.h"
#include "Session.h"

void SessionManager::Add(const std::shared_ptr<Session>& session)
{
    std::lock_guard<std::mutex> lock(m_lock);
    m_sessions[session->Id()] = session;
}

void SessionManager::Remove(uint64_t id)
{
    std::shared_ptr<Session> removed;
    {
        std::lock_guard<std::mutex> lock(m_lock);
        auto it = m_sessions.find(id);
        if (it == m_sessions.end())
            return;
        removed = std::move(it->second);
        m_sessions.erase(it);
    }
    // removed가 여기서 마지막 참조라면 소멸자는 락 밖에서 불린다.
}

size_t SessionManager::Count() const
{
    std::lock_guard<std::mutex> lock(m_lock);
    return m_sessions.size();
}

std::vector<std::shared_ptr<Session>> SessionManager::Snapshot() const
{
    std::lock_guard<std::mutex> lock(m_lock);

    std::vector<std::shared_ptr<Session>> list;
    list.reserve(m_sessions.size());
    for (auto& kv : m_sessions)
        list.push_back(kv.second);
    return list;
}

void SessionManager::Broadcast(uint16_t packetId, const void* body, uint16_t len)
{
    for (auto& s : Snapshot())
        s->Send(packetId, body, len);
}

void SessionManager::DisconnectAll()
{
    for (auto& s : Snapshot())
        s->Disconnect("server shutdown");
}
