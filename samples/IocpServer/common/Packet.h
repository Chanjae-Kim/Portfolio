#pragma once
#include <cstdint>

// 모든 패킷 앞에 붙는 헤더. size는 헤더를 포함한 전체 길이.
#pragma pack(push, 1)
struct PacketHeader
{
    uint16_t size;
    uint16_t id;
};
#pragma pack(pop)

enum PacketId : uint16_t
{
    C2S_ECHO = 1,
    S2C_ECHO = 2,
    C2S_CHAT = 3,
    S2C_CHAT = 4,
};

constexpr uint16_t HEADER_SIZE = sizeof(PacketHeader);
constexpr uint16_t MAX_PACKET_SIZE = 4096;
