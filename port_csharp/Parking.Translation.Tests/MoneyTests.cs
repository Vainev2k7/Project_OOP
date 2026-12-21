using Parking.Translation;
using Xunit;

namespace Parking.Translation.Tests;

// Cùng dữ liệu với tests/test_quy_money.cpp (C++).
public class MoneyTests
{
    // ===== Hợp lệ =====
    [Fact]
    public void TaoVaCong()
    {
        Assert.Equal(0, new Money(0).Vnd);
        Assert.Equal(54_000, (new Money(4_000) + new Money(50_000)).Vnd);
        Assert.Equal(150_000, new Money(50_000).Times(3).Vnd);
        Assert.Equal(6_000, new Money(10_000).CheckedSub(new Money(4_000)).Vnd);
    }

    [Fact]
    public void SoSanhTheoGiaTri()
    {
        Assert.True(new Money(4_000) == new Money(4_000));
        Assert.True(new Money(4_000) != new Money(5_000));
        Assert.False(new Money(4_000) != new Money(4_000));
        Assert.True(new Money(4_000) < new Money(5_000));
        Assert.Equal(0, new Money(4_000).CompareTo(new Money(4_000)));
        Assert.Equal(new Money(4_000).GetHashCode(), new Money(4_000).GetHashCode());
    }

    // ===== Biên =====
    [Fact]
    public void Bien()
    {
        Assert.Equal(0, new Money(4_000).CheckedSub(new Money(4_000)).Vnd);   // trừ bằng nhau ra 0
        Assert.Equal(0, new Money(3_000).SubFloorZero(new Money(10_000)).Vnd); // chạm sàn 0
        Assert.Equal(0, new Money(50_000).Times(0).Vnd);
        Assert.Equal(long.MaxValue, (new Money(long.MaxValue - 1) + new Money(1)).Vnd);
        Assert.Equal(Money.Zero, default(Money));   // khác C++: struct C# có giá trị mặc định, và nó là 0đ hợp lệ
    }

    // ===== Cố tình vi phạm =====
    [Fact]
    public void ViPham()
    {
        Assert.Throws<DomainException>(() => new Money(-1));
        Assert.Throws<DomainException>(() => new Money(3_000).CheckedSub(new Money(10_000)));
        Assert.Throws<DomainException>(() => new Money(4_000).Times(-1));
        Assert.Throws<DomainException>(() => new Money(long.MaxValue) + new Money(1));
        Assert.Throws<DomainException>(() => new Money(long.MaxValue / 2 + 1).Times(2));
    }
}
