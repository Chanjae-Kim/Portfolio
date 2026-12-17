using DriverPluginHost;
using Xunit;

namespace DriverPluginHost.Tests;

/// <summary>테스트용 가짜 드라이버: 장비 없이 고정값을 돌려준다</summary>
public sealed class FakeGasDriver : IDeviceDriver
{
    public string DeviceType => "GAS";
    public bool Connected { get; private set; }
    public bool Connect(DriverSettings settings) => Connected = settings.Port > 0;
    public IReadOnlyDictionary<string, double> Poll() => new Dictionary<string, double> { ["H2"] = 12.5 };
    public void Dispose() { }
}

public sealed class FakeTempDriver : IDeviceDriver
{
    public string DeviceType => "TEMP";
    public bool Connect(DriverSettings settings) => true;
    public IReadOnlyDictionary<string, double> Poll() => new Dictionary<string, double> { ["T1"] = 36.6 };
    public void Dispose() { }
}

public class DriverCatalogTests
{
    private static DriverCatalog CatalogWithTestDrivers()
    {
        var catalog = new DriverCatalog();
        catalog.Register(typeof(FakeGasDriver).Assembly);
        return catalog;
    }

    [Fact]
    public void Registers_all_driver_types_with_assembly_version()
    {
        var catalog = CatalogWithTestDrivers();
        Assert.Equal(new[] { "GAS", "TEMP" }, catalog.Drivers.Select(d => d.DeviceType).OrderBy(x => x));
        Assert.All(catalog.Drivers, d => Assert.Equal(new Version(2, 3, 1, 0), d.Version));
    }

    [Fact]
    public void Creates_driver_by_name_case_insensitively_and_polls()
    {
        using var driver = CatalogWithTestDrivers().Create("gas");
        Assert.True(driver.Connect(new DriverSettings("127.0.0.1", 502)));
        Assert.Equal(12.5, driver.Poll()["H2"]);
    }

    [Fact]
    public void Unknown_device_type_lists_installed_types()
    {
        var ex = Assert.Throws<KeyNotFoundException>(() => CatalogWithTestDrivers().Create("PD"));
        Assert.Contains("GAS", ex.Message);
    }

    [Fact]
    public void Registering_same_assembly_twice_reports_duplicate()
    {
        var catalog = CatalogWithTestDrivers();
        Assert.Throws<InvalidOperationException>(() => catalog.Register(typeof(FakeGasDriver).Assembly));
    }

    [Fact]
    public void Broken_dll_is_recorded_not_fatal()
    {
        // 드라이버 폴더에 손상된 DLL 이 섞여 있어도 나머지 로딩은 계속되어야 한다
        string dir = Directory.CreateTempSubdirectory("drivers").FullName;
        try
        {
            File.WriteAllText(Path.Combine(dir, "Broken.dll"), "not a dll");
            var catalog = new DriverCatalog();
            catalog.LoadFromDirectory(dir);
            Assert.Single(catalog.Failures);
            Assert.Empty(catalog.Drivers);
        }
        finally
        {
            Directory.Delete(dir, recursive: true);
        }
    }
}
