#pragma once
#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

class Session;

class SessionManager
{
public:
    uint64_t NextId() { return m_nextId++; }

    void Add(const std::shared_ptr<Session>& session);
    void Remove(uint64_t id);
    size_t Count() const;

    // 락을 잡은 채로 세션 함수를 부르지 않도록, 목록을 복사해서 돌려준다.
    std::vector<std::shared_ptr<Session>> Snapshot() const;

    void Broadcast(uint16_t packetId, const void* body, uint16_t len);
    void DisconnectAll();

private:
    mutable std::mutex m_lock;
    std::unordered_map<uint64_t, std::shared_ptr<Session>> m_sessions;
    std::atomic<uint64_t> m_nextId{ 1 };
};
