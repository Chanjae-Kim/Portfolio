namespace DriverPluginHost;

/// <summary>
/// 센서/장비 드라이버가 구현하는 공통 계약.
///
/// 호스트(I/O 수집 프로그램)는 이 인터페이스만 알고, 장비별 프로토콜(Modbus, 시리얼 등)은
/// 각 드라이버 DLL 안에 숨긴다. 그래서 새 장비가 추가되어도 호스트는 고치지 않고
/// 드라이버 DLL 하나만 만들어 폴더에 넣으면 된다.
/// </summary>
public interface IDeviceDriver : IDisposable
{
    /// <summary>설정 파일에서 이 드라이버를 가리킬 때 쓰는 고유 이름 (예: "DGA", "PD")</summary>
    string DeviceType { get; }

    /// <summary>장비 연결. 실패하면 false — 호스트는 재시도 주기를 스스로 관리한다.</summary>
    bool Connect(DriverSettings settings);

    /// <summary>한 주기 측정값을 읽는다. 키는 포인트 이름, 값은 공학 단위로 변환된 값.</summary>
    IReadOnlyDictionary<string, double> Poll();
}

/// <summary>드라이버에 넘기는 접속 설정 (장비 종류와 무관한 공통 항목만)</summary>
public sealed record DriverSettings(string Address, int Port, int TimeoutMs = 1000);
