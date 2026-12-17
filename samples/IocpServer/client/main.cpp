// 부하/검증용 클라이언트.
// 클라이언트 N개가 동시에 붙어서 에코 패킷을 보내고, 돌아온 내용이 같은지 확인한다.
// 일부러 패킷을 쪼개 보내거나 여러 개를 붙여 보내서 서버의 패킷 조립을 시험한다.
#include <winsock2.h>
#include <ws2tcpip.h>
#include "../common/Packet.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <thread>
#include <vector>

namespace
{
    std::atomic<int> g_connected{ 0 };
    std::atomic<int> g_ok{ 0 };
    std::atomic<int> g_fail{ 0 };

    bool SendAll(SOCKET s, const char* data, int len)
    {
        while (len > 0)
        {
            int n = send(s, data, len, 0);
            if (n <= 0)
                return false;
            data += n;
            len -= n;
        }
        return true;
    }

    bool RecvAll(SOCKET s, char* data, int len)
    {
        while (len > 0)
        {
            int n = recv(s, data, len, 0);
            if (n <= 0)
                return false;
            data += n;
            len -= n;
        }
        return true;
    }

    std::vector<char> MakePacket(uint16_t id, const std::string& body)
    {
        std::vector<char> packet(HEADER_SIZE + body.size());
        PacketHeader header{ static_cast<uint16_t>(packet.size()), id };
        memcpy(packet.data(), &header, HEADER_SIZE);
        memcpy(packet.data() + HEADER_SIZE, body.data(), body.size());
        return packet;
    }

    bool RecvEcho(SOCKET s, const std::string& expected)
    {
        PacketHeader header;
        if (!RecvAll(s, reinterpret_cast<char*>(&header), HEADER_SIZE))
            return false;

        std::string body(header.size - HEADER_SIZE, '\0');
        if (!body.empty() && !RecvAll(s, &body[0], static_cast<int>(body.size())))
            return false;

        return header.id == S2C_ECHO && body == expected;
    }

    void RunClient(const char* host, uint16_t port, int index, int rounds)
    {
        SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        inet_pton(AF_INET, host, &addr.sin_addr);

        if (connect(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR)
        {
            printf("client %d: connect failed (%d)\n", index, WSAGetLastError());
            g_fail += rounds;
            closesocket(s);
            return;
        }
        ++g_connected;

        std::mt19937 rng(index);
        std::uniform_int_distribution<int> sizeDist(1, 1000);

        for (int r = 0; r < rounds; ++r)
        {
            std::string a = "c" + std::to_string(index) + "-r" + std::to_string(r) + "-";
            a.append(sizeDist(rng), static_cast<char>('a' + r % 26));
            std::string b = a + "-second";

            auto pa = MakePacket(C2S_ECHO, a);
            auto pb = MakePacket(C2S_ECHO, b);
            bool sent = true;

            switch (r % 3)
            {
            case 0: // 정상: 한 번에 하나씩
                sent = SendAll(s, pa.data(), (int)pa.size()) && SendAll(s, pb.data(), (int)pb.size());
                break;

            case 1: // 쪼개서: 헤더 중간에서 한 번 끊고 잠깐 쉰다
                sent = SendAll(s, pa.data(), 3);
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
                sent = sent && SendAll(s, pa.data() + 3, (int)pa.size() - 3)
                            && SendAll(s, pb.data(), (int)pb.size());
                break;

            case 2: // 붙여서: 두 패킷을 send 한 번으로
            {
                std::vector<char> merged(pa);
                merged.insert(merged.end(), pb.begin(), pb.end());
                sent = SendAll(s, merged.data(), (int)merged.size());
                break;
            }
            }

            if (sent && RecvEcho(s, a) && RecvEcho(s, b))
                ++g_ok;
            else
                ++g_fail;
        }

        closesocket(s);
    }
}

int main(int argc, char* argv[])
{
    const char* host = argc > 1 ? argv[1] : "127.0.0.1";
    uint16_t port = argc > 2 ? static_cast<uint16_t>(atoi(argv[2])) : 7777;
    int clients = argc > 3 ? atoi(argv[3]) : 100;
    int rounds = argc > 4 ? atoi(argv[4]) : 30;

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    printf("clients=%d rounds=%d -> %s:%u\n", clients, rounds, host, port);
    auto begin = std::chrono::steady_clock::now();

    std::vector<std::thread> threads;
    for (int i = 0; i < clients; ++i)
        threads.emplace_back(RunClient, host, port, i, rounds);
    for (auto& t : threads)
        t.join();

    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - begin).count();

    printf("connected=%d ok=%d fail=%d (%lld ms)\n",
           g_connected.load(), g_ok.load(), g_fail.load(), ms);

    WSACleanup();
    return g_fail == 0 ? 0 : 1;
}
