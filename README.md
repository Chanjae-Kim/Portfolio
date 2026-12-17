# 김찬재 — Windows Application / 산업 설비 관제 SW 개발자

> C#/.NET·WPF와 C++ MFC로 **현장 장비와 통신하는 Windows 애플리케이션과 관제 시스템**을 개발·운영해 온 약 8년 차 개발자입니다.
> 예외 상황을 먼저 설계하고, 장애는 원인이 밝혀질 때까지 추적합니다.

| 항목 | 내용 |
|---|---|
| 경력 | 약 7년 9개월 (2018.12 ~ 현재, 2026.12 기준) |
| 주력 | C# / WPF (MVVM, DI), C++ MFC, 장비 통신 (Modbus, DNP3.0, TCP/IP, MQTT, Serial) |
| 도메인 | 변전설비 예방진단, 교통정보(BIS), 화재감시, 수처리 SCADA, 시뮬레이터 |

---

## 이 저장소에 대해

실무 코드는 회사·고객사 자산이므로 **원본 소스를 싣지 않았습니다.** 대신

1. **[프로젝트 문서](projects/)** — 각 프로젝트의 상황, 맡은 역할, 구조, 문제 해결 과정, 성과
2. **[재작성 예시 코드](samples/)** — 실무에서 쓴 기법을 일반화해 **새로 작성한** 작은 예제와 개인 프로젝트 (빌드·테스트 포함)

로 구성했습니다. 예시 코드에는 회사 코드, 고객 정보, 실제 프로토콜 사양이 들어 있지 않습니다.

---

## 대표 프로젝트

| # | 프로젝트 | 기간 | 역할 | 기술 | 핵심 성과 |
|---|---|---|---|---|---|
| 1 | [BIS 가공서버 분석·개선](projects/01-bis-arrival-server.md) | 2025.01 ~ 현재 | 인수·분석, 로직 개선, 장애 대응 | C++ MFC, Win32, Oracle, Python FastAPI | 도착정보 신뢰도 **84.9% → 91.8%** |
| 2 | [원격 빌딩 화재감시 시스템 (FMS)](projects/02-fms-fire-monitoring.md) | 2025.05 ~ 2025.12 | 설계·개발 전반 | C#, DotNetty, WPF, MariaDB, MQTT | 장비 **250대 동시 접속** 부하 검증 |
| 3 | [예방진단 차세대 HMI (GM4000)](projects/03-pdm-gm4000-hmi.md) | 2026.08 ~ 현재 | HMI 재설계, 해외 현장 대응 | C# WPF, MVVM, DI, WebView2 | 레거시 → 4개 프로젝트 MVVM 구조 전환 |
| 4 | [변전설비 예방진단 시스템 (HSPDM)](projects/04-hspdm-predictive-diagnosis.md) | 2018.12 ~ 2023.01 | HMI·I/O Driver 개발, 현장 대응 | C++ MFC, MS SQL, Modbus, NI-DAQmx | 센서 **10여 종** 드라이버 DLL 분리 |
| 5 | [모듈형 수처리 관제 (NAIAD)](projects/05-naiad-water-treatment.md) | 2023.06 ~ 2024.01 | 제안·설계·개발 | C#, ASP.NET, WPF, Modbus TCP, WebSocket | 장비 없는 연동 테스트 환경 구축 |
| 6 | [DNP3.0 기반 SCADA / 관제 HMI](projects/06-dnp3-scada.md) | 2021 ~ 2022 | 통신 모듈·HMI 개발 | C# WPF, DNP3.0, Named Pipe, Oracle | 주/백업 이중화 통신 |
| 7 | [BIS 노선 편집기 / 유지보수](projects/07-bis-route-editor.md) | 2021.12 ~ 2025.10 | 신규 개발, 유지보수 | C# WPF, MVVM, Oracle, DotNetty | 정류장 약 4,500개 편집 도구 |

---

## 재작성 예시 코드

| 예제 | 언어 | 무엇을 보여주나 | 관련 프로젝트 |
|---|---|---|---|
| [FrameCodec](samples/FrameCodec/) | C# | TCP/시리얼 스트림의 분할·병합 수신, 쓰레기 바이트 재동기화, CRC 검증 | FMS, BIS 중계 서버 재구현 |
| [DriverPluginHost](samples/DriverPluginHost/) | C# | 장비 드라이버를 DLL 로 분리하고 버전을 관리하는 플러그인 구조 | 예방진단 I/O Driver |
| [arrival-eta](samples/arrival-eta/) | C++17 | 정류장 도착예정 계산: 앞차/뒤차 분리, 지나친 정류장, 순환노선 종점 처리 | BIS 가공서버 |
| [IocpServer](samples/IocpServer/) | C++17 | Windows IOCP TCP 서버: AcceptEx, 세션 수명 관리, 패킷 조립, send 큐, 핸들러 분리, 크래시 덤프 | 개인 프로젝트 |

모두 외부 장비 없이 빌드·테스트가 돌아갑니다. 실행 방법은 [samples/README.md](samples/README.md) 참고.

---

## 기술 스택

| 분야 | 내용 |
|---|---|
| 언어 | C#, C++, Python |
| UI / 프레임워크 | WPF (MVVM, CommunityToolkit.Mvvm, MvvmLight, DI), MFC, ASP.NET, .NET Framework 4.x ~ .NET 7 |
| 통신 / 프로토콜 | TCP/IP, UDP, DotNetty, MQTT, Modbus TCP/RTU, DNP3.0, OPC UA, REST, WebSocket, Named Pipe, 공유메모리, Serial (RS-485/232) |
| 데이터베이스 | MS SQL, Oracle, MariaDB, MySQL, PostgreSQL, SQLite |
| 도구 | Visual Studio, Git, Wireshark (패킷 분석) |

## 경력

| 회사 | 기간 | 주요 프로젝트 |
|---|---|---|
| 에스비앤비 | 2024.01 ~ 재직 중 | 화재감시(FMS), BIS 가공서버, 예방진단 GM4000 HMI, BIS 유지보수 |
| 비즈데이터 | 2023.06 ~ 2024.01 | 모듈형 수처리 관제(NAIAD), 수처리 SCADA 유지보수 |
| 제이브이지 | 2018.12 ~ 2023.01 | 변전설비 예방진단(HSPDM), 배수갑문 SCADA, BIS 노선 편집기 |
