#include "Handlers.h"
#include "PacketHandler.h"
#include "Session.h"
#include "SessionManager.h"
#include "../common/Packet.h"
#include <string>

void RegisterHandlers(PacketHandler& handler, SessionManager& manager)
{
    handler.Register(C2S_ECHO, [](const std::shared_ptr<Session>& session, const char* body, uint16_t len)
    {
        session->Send(S2C_ECHO, body, len);
    });

    handler.Register(C2S_CHAT, [&manager](const std::shared_ptr<Session>& session, const char* body, uint16_t len)
    {
        std::string msg = "[" + std::to_string(session->Id()) + "] " + std::string(body, len);
        if (msg.size() > MAX_PACKET_SIZE - HEADER_SIZE)
            msg.resize(MAX_PACKET_SIZE - HEADER_SIZE);

        manager.Broadcast(S2C_CHAT, msg.data(), static_cast<uint16_t>(msg.size()));
    });
}
