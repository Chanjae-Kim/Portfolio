#include "PacketHandler.h"

void PacketHandler::Register(uint16_t id, Func func)
{
    m_handlers[id] = std::move(func);
}

bool PacketHandler::Dispatch(const std::shared_ptr<Session>& session, uint16_t id, const char* body, uint16_t len) const
{
    auto it = m_handlers.find(id);
    if (it == m_handlers.end())
        return false;

    it->second(session, body, len);
    return true;
}
