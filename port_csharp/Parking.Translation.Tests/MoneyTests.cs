// Cùng dữ liệu với tests/test_quy_money.cpp.
namespace Parking.Translation.Tests;

public sealed class MoneyTests
{
    [Fact]
    public void Arithmetic_MatchesCpp()
    {
        Assert.Equal(54000, (new Money(4000) + new Money(50000)).Vnd);
        Assert.Equal(150000, new Money(50000).Times(3).Vnd);
        Assert.Equal(0, new Money(50000).Times(0).Vnd);
        Assert.Equal(6000, new Money(10000).CheckedSub(new Money(4000)).Vnd);
        Assert.Equal(0, new Money(3000).SubFloorZero(new Money(10000)).Vnd);
        Assert.Equal(long.MaxValue, (new Money(long.MaxValue - 1) + new Money(1)).Vnd);
        Assert.Equal(0, default(Money).Vnd);
    }

    [Fact]
    public void Equality_And_Order_AreByValue()
    {
        Assert.True(new Money(4000) == new Money(4000));
        Assert.True(new Money(4000) != new Money(5000));
        Assert.True(new Money(4000) < new Money(5000));
        Assert.Equal(new Money(4000).GetHashCode(), new Money(4000).GetHashCode());
    }

    [Fact]
    public void Violations_AreRejected()
    {
        Assert.Throws<DomainError>(() => new Money(-1));
        Assert.Throws<DomainError>(() => new Money(3000).CheckedSub(new Money(10000)));
        Assert.Throws<DomainError>(() => new Money(4000).Times(-1));
        Assert.Throws<DomainError>(() => new Money(long.MaxValue) + new Money(1));
        Assert.Throws<DomainError>(() => new Money(long.MaxValue / 2 + 1).Times(2));
    }
}
