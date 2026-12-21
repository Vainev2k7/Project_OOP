namespace Parking.Translation;

/// <summary>
/// Dịch từ parking::Money. CAM KẾT (Value Object): Vnd >= 0; bất biến; cộng/nhân từ chối tràn số; so sánh theo giá trị.
/// readonly struct dùng được vì default(Money) = 0đ là giá trị hợp lệ.
/// </summary>
public readonly struct Money : IEquatable<Money>, IComparable<Money>
{
    public long Vnd { get; }

    public Money(long vnd)
    {
        if (vnd < 0) throw new DomainError("Money: số tiền âm");
        Vnd = vnd;
    }

    public static Money operator +(Money a, Money b)
    {
        if (a.Vnd > long.MaxValue - b.Vnd) throw new DomainError("Money: tràn số khi cộng");
        return new Money(a.Vnd + b.Vnd);
    }

    public Money Times(int factor)
    {
        if (factor < 0) throw new DomainError("Money: hệ số nhân âm");
        if (factor > 0 && Vnd > long.MaxValue / factor) throw new DomainError("Money: tràn số khi nhân");
        return new Money(Vnd * factor);
    }

    public Money CheckedSub(Money other)
    {
        if (Vnd < other.Vnd) throw new DomainError("Money: kết quả trừ âm");
        return new Money(Vnd - other.Vnd);
    }

    public Money SubFloorZero(Money other) => new(Vnd <= other.Vnd ? 0 : Vnd - other.Vnd);

    public bool Equals(Money other) => Vnd == other.Vnd;
    public override bool Equals(object? obj) => obj is Money m && Equals(m);
    public override int GetHashCode() => Vnd.GetHashCode();
    public int CompareTo(Money other) => Vnd.CompareTo(other.Vnd);
    public static bool operator ==(Money a, Money b) => a.Equals(b);
    public static bool operator !=(Money a, Money b) => !a.Equals(b);
    public static bool operator <(Money a, Money b) => a.Vnd < b.Vnd;
    public static bool operator >(Money a, Money b) => a.Vnd > b.Vnd;
    public static bool operator <=(Money a, Money b) => a.Vnd <= b.Vnd;
    public static bool operator >=(Money a, Money b) => a.Vnd >= b.Vnd;
    public override string ToString() => $"{Vnd}đ";
}
