# 재작성 예시 코드

실무에서 반복해 쓴 기법을 **회사 코드 없이 처음부터 새로 작성한** 작은 예제입니다.
실제 프로토콜 사양, 고객 정보, 회사 소스는 들어 있지 않습니다.

| 예제 | 핵심 | 테스트 |
|---|---|---|
| [FrameCodec](FrameCodec/) | 스트림에서 프레임 잘라내기: 분할/병합 수신, 쓰레기 바이트 재동기화, CRC-16/MODBUS 검증, 가짜 STX 대응 | xUnit 9개 |
| [DriverPluginHost](DriverPluginHost/) | 장비 드라이버 DLL 플러그인 구조: 자동 등록, 버전 표시, 중복·손상 DLL 처리 | xUnit 5개 |
| [arrival-eta](arrival-eta/) | 정류장 도착예정 계산: 앞차/뒤차, 지나친 정류장, GPS 흔들림 허용, 순환노선 종점, 회차지 대기 | 자체 테스트 6개 |
| [IocpServer](IocpServer/) | IOCP TCP 서버: AcceptEx, shared_ptr 로 세션 수명 관리, 분할/병합 패킷 조립, send 큐, 패킷 핸들러 분리 | 부하 클라이언트 (500명 × 20라운드 실패 0) |

## 실행

C# 예제 (.NET 8 SDK 필요)

```powershell
cd samples/FrameCodec;       dotnet test
cd samples/DriverPluginHost; dotnet test
```

C++ 예제 (Visual Studio 개발자 명령 프롬프트 또는 g++)

```powershell
cd samples/arrival-eta
cl /std:c++17 /EHsc /W4 /WX /utf-8 arrival_eta.cpp test_arrival_eta.cpp
.\test_arrival_eta.exe
```

C++ IOCP 서버 (Visual Studio 2022, CMake)

```powershell
cd samples/IocpServer
cmake -S . -B build
cmake --build build --config RelWithDebInfo
.\build\RelWithDebInfo\server.exe 7777
# 다른 창에서
.\build\RelWithDebInfo\client.exe 127.0.0.1 7777 500 20
```

```bash
g++ -std=c++17 -Wall -Wextra -Werror arrival_eta.cpp test_arrival_eta.cpp -o test && ./test
```

## 설계 메모

- **FrameCodec** — 손상된 데이터 안의 `0x02` 가 가짜 STX 로 잡히면, 스트림만 보고는 진짜인지 알 수 없어 가짜 LEN 만큼 기다리게 됩니다.
  그래서 `maxBodyLength` 를 프로토콜 실제 최대값으로 좁히고, 호출 측에 **수신 공백 타임아웃 → `Reset()`** 을 두도록 했습니다.
  이 경우를 재현하는 테스트(`False_stx_with_large_length_waits_until_reset`)를 포함했습니다.
- **DriverPluginHost** — 드라이버 폴더에 손상된 DLL 이 섞여 있어도 전체 로딩을 멈추지 않고 실패 목록에 남깁니다. 같은 장비 종류가 두 DLL 에 있으면 모호하므로 오류로 알립니다.
- **arrival-eta** — 순환노선 종점은 위치(offset)만 보면 기점과 구분되지 않으므로, 위치가 아닌 **운행 상태**로 판단합니다.
- **IocpServer** — I/O 를 걸 때 `OVERLAPPED` 확장 구조체에 세션의 `shared_ptr` 을 잡아 두고, 완료 통지에서 놓습니다. 걸린 I/O 가 남아 있는 동안 세션이 해제되지 않고, 소켓은 마지막 참조가 사라질 때만 닫습니다.
