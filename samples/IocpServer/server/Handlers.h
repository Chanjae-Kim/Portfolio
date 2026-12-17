#pragma once

class PacketHandler;
class SessionManager;

// 실제 서버 로직(컨텐츠)은 여기에만 둔다. 네트워크 계층과 분리되어 있다.
void RegisterHandlers(PacketHandler& handler, SessionManager& manager);
