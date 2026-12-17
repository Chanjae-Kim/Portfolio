# IocpServer

Windows IOCP 기반 TCP 서버. 에코와 채팅 브로드캐스트 패킷을 처리한다.

## 구조

```
common/Packet.h        패킷 헤더(size, id)와 패킷 ID
server/
  IocpCore             완료 포트 + 워커 스레드. 완료된 I/O를 IocpObject에 넘기기만 함
  IoContext.h          OVERLAPPED 확장, IocpObject 인터페이스
  Listener             AcceptEx로 accept를 미리 걸어 둠
  Session              recv 패킷 조립, send 큐
  SessionManager       세션 목록, 브로드캐스트
  PacketHandler        패킷 ID -> 처리 함수 표
  Handlers             실제 컨텐츠 로직 (에코, 채팅)
  CrashDump            비정상 종료 시 미니덤프 저장
client/main.cpp        부하/검증용 클라이언트
```

계층을 나눈 기준

- IocpCore는 세션이나 패킷을 모른다. `IocpObject`만 안다.
- Session은 패킷 내용을 모른다. 다 모인 패킷을 `PacketHandler`에 넘긴다.
- 새 패킷은 `Handlers.cpp`에 `Register`만 추가하면 된다. 네트워크 코드는 손대지 않는다.

## 빌드

Visual Studio 2022에서 폴더 열기(CMake) 또는

```
cmake -S . -B build
cmake --build build --config RelWithDebInfo
```

## 실행

```
server.exe [port]                       기본 7777, 콘솔에서 stat / crash / quit
client.exe [ip] [port] [clients] [rounds]
```

## 테스트 결과 (로컬, 16 스레드)

| 클라이언트 | 라운드 | 패킷 왕복 | 실패 |
|---|---|---|---|
| 100 | 30 | 6,000 | 0 |
| 500 | 20 | 20,000 | 0 |

클라이언트는 라운드마다 정상 전송 / 헤더 중간에서 쪼개기 / 두 패킷 붙이기를 번갈아 보낸다.
비정상 크기 패킷을 보내면 서버가 연결을 끊고, RST로 끊긴 연결도 정리되는 것을 확인했다.
테스트 후 접속 604건, 종료 604건으로 남은 세션 없음.
