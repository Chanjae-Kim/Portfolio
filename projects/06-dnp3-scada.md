# DNP3.0 기반 SCADA 통신 모듈 / 관제 HMI

| 항목 | 내용 |
|---|---|
| 기간 | 2021 ~ 2022.10 (제이브이지) |
| 역할 | 통신 모듈 · HMI · 트렌드 뷰어 개발, 현장 디버깅 |
| 기술 | C# WPF (.NET Framework 4.7.2), DNP3.0 (opendnp3), Hprose RPC, Named Pipe, Oracle, SQLite, LiveCharts |

## 관제 HMI (2021)

- DNP3 통신 모듈과 **Named Pipe 기반 프로세스 간 통신** 구현
- AI/DI/DO · 계산 포인트 편집, 설비 생성, 이력·계측·제어 화면 개발 (설비 60개, 포인트 약 420개)
- 계산 포인트 **수식 처리 스케줄러** 개발 → 이후 공항 배수갑문 SCADA 의 기반 코드로 재사용

## 공항 배수갑문 통합관리 SCADA (2022.03 ~ 2022.10)

```mermaid
flowchart LR
    RTU1[현장 제어기] -- DNP3.0 --> COMM[통신 모듈]
    COMM -. 주 / 백업 이중화 .- COMM2[백업 경로]
    COMM -- RPC --> HMI[HMI]
    COMM --> DB[(Oracle)]
    DB --> TR[수위 트렌드 뷰어]
```

- **DNP3.0 통신 모듈**: 주/백업 **이중화 접속**, 시간 동기화, RPC 로 HMI 연동
- 내·외수위 **트렌드 뷰어**: 기간 조회, Min/Max 표시, 다크/화이트 테마
- 현장 디버깅으로 프로세스 간 통신 데이터 형식 오류, 화면 갱신 버그 수정
- 정보보안 점검(서버, DBMS, 보안장비) 대응
