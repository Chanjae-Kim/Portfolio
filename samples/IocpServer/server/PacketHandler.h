#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <unordered_map>

class Session;

// 패킷 ID -> 처리 함수 표.
// 새 패킷을 추가할 때 세션이나 네트워크 코드는 건드리지 않고 Register만 하면 된다.
// 서버 시작 전에 등록을 끝내고, 이후에는 읽기만 하므로 락을 걸지 않는다.
class PacketHandler
{
public:
    using Func = std::function<void(const std::shared_ptr<Session>&, const char* body, uint16_t len)>;

    void Register(uint16_t id, Func func);
    bool Dispatch(const std::shared_ptr<Session>& session, uint16_t id, const char* body, uint16_t len) const;

private:
    std::unordered_map<uint16_t, Func> m_handlers;
};
