using System.Reflection;

namespace DriverPluginHost;

/// <summary>발견된 드라이버 한 종류의 정보. 현장 설치 버전 확인 화면에 그대로 표시한다.</summary>
public sealed record DriverInfo(string DeviceType, string AssemblyName, Version Version, Type ImplementationType);

/// <summary>
/// 드라이버 DLL 들을 찾아 등록하고, 이름으로 인스턴스를 만들어 주는 카탈로그.
///
/// - 폴더 안의 DLL 을 읽어 <see cref="IDeviceDriver"/> 구현 타입을 찾는다.
/// - DLL 마다 어셈블리 버전을 기록해, 현장에 어떤 버전이 깔려 있는지 바로 확인할 수 있게 한다.
/// - 같은 DeviceType 이 두 DLL 에 있으면 어느 것이 쓰일지 모호하므로 오류로 알린다.
/// - 읽을 수 없는 DLL(손상, 다른 아키텍처 등)은 전체를 멈추지 않고 실패 목록에 남긴다.
/// </summary>
public sealed class DriverCatalog
{
    private readonly Dictionary<string, DriverInfo> _drivers = new(StringComparer.OrdinalIgnoreCase);
    private readonly List<(string Path, string Reason)> _failures = new();

    public IReadOnlyCollection<DriverInfo> Drivers => _drivers.Values;

    /// <summary>로드하지 못한 DLL 과 이유. 호스트는 시작 로그에 이 목록을 남긴다.</summary>
    public IReadOnlyList<(string Path, string Reason)> Failures => _failures;

    /// <summary>폴더 안의 *.dll 을 모두 검사해 드라이버를 등록한다.</summary>
    public void LoadFromDirectory(string directory)
    {
        foreach (string path in Directory.EnumerateFiles(directory, "*.dll"))
        {
            Assembly assembly;
            try
            {
                assembly = Assembly.LoadFrom(path);
            }
            catch (Exception ex) when (ex is BadImageFormatException or FileLoadException)
            {
                // 드라이버가 아닌 DLL 이나 손상된 파일: 기록하고 다음 파일로 넘어간다
                _failures.Add((path, ex.GetType().Name));
                continue;
            }
            Register(assembly);
        }
    }

    /// <summary>어셈블리 안의 드라이버 구현 타입을 모두 등록한다.</summary>
    public void Register(Assembly assembly)
    {
        var name = assembly.GetName();
        foreach (Type type in assembly.GetExportedTypes())
        {
            if (!typeof(IDeviceDriver).IsAssignableFrom(type) || type.IsAbstract || type.IsInterface)
                continue;
            if (type.GetConstructor(Type.EmptyTypes) is null)
            {
                _failures.Add((assembly.Location, $"{type.FullName}: 매개변수 없는 생성자가 없음"));
                continue;
            }

            // DeviceType 을 읽으려면 인스턴스가 필요하다 — 생성자는 가볍게 유지한다는 드라이버 규약을 전제로 한다
            using var probe = (IDeviceDriver)Activator.CreateInstance(type)!;
            if (_drivers.TryGetValue(probe.DeviceType, out var existing))
                throw new InvalidOperationException(
                    $"장비 종류 '{probe.DeviceType}' 가 {existing.AssemblyName} 과 {name.Name} 에 중복 정의되어 있습니다.");

            _drivers[probe.DeviceType] = new DriverInfo(probe.DeviceType, name.Name ?? "?", name.Version ?? new Version(0, 0), type);
        }
    }

    /// <summary>설정 파일의 장비 종류 이름으로 새 드라이버 인스턴스를 만든다.</summary>
    public IDeviceDriver Create(string deviceType)
    {
        if (!_drivers.TryGetValue(deviceType, out var info))
            throw new KeyNotFoundException($"'{deviceType}' 드라이버가 설치되어 있지 않습니다. 등록된 종류: {string.Join(", ", _drivers.Keys)}");
        return (IDeviceDriver)Activator.CreateInstance(info.ImplementationType)!;
    }
}
