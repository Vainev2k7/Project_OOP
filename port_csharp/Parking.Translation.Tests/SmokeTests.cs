using Parking.Translation;
using Xunit;

namespace Parking.Translation.Tests;

/// <summary>
/// Test khói xác nhận khung Parking.Translation (.NET 8 + xUnit + Nullable enable) hoạt động sạch.
/// Quý, Pho, Huy thêm các bộ test tương ứng cho Money, FeeSchedule, Zone, IPricingPolicy/TicketPricingPolicy.
/// </summary>
public sealed class SmokeTests
{
    [Fact]
    public void DomainError_PreservesMessage()
    {
        var err = new DomainError("Vi phạm cam kết nghiệp vụ");
        Assert.Equal("Vi phạm cam kết nghiệp vụ", err.Message);
    }

    [Fact]
    public void DomainError_RejectsEmptyMessage()
    {
        Assert.Throws<ArgumentException>(() => new DomainError("   "));
    }

    [Fact]
    public void EnumValues_MatchCppDomainOrder()
    {
        Assert.Equal(0, (int)ZoneType.Bicycle);
        Assert.Equal(1, (int)ZoneType.Motorbike);
        Assert.Equal(2, (int)ZoneType.Car);
        Assert.Equal(0, (int)ExitReason.Normal);
        Assert.Equal(3, (int)ExitReason.PlateTypo);
    }
}
