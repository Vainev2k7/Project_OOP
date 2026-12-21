namespace Parking.Translation;

/// <summary>
/// Số tiền VND, dịch từ parking::Money (C++).
/// CAM KẾT:
/// - Vnd &gt;= 0 trong suốt vòng đời; kiểm tra ở constructor (ném DomainException nếu âm).
/// - Bất biến: readonly struct, không setter; mọi phép tính trả về Money mới.
/// - Cộng/nhân tràn long bị từ chối bằng DomainException, không bao giờ tràn ngầm.
/// Khác C++: struct C# luôn có default(Money) không qua constructor. Giá trị đó là 0đ, vẫn thoả cam kết.
/// </summary>
public readonly struct Money : IEquatable<Money>, IComparable<Money>
{
    public static readonly Money Zero = new(0);

    private readonly long _vnd;

    public Money(long vnd)
    {
        if (vnd < 0) throw new DomainException("Money: số tiền âm");
        _vnd = vnd;
    }

    public long Vnd => _vnd;

    public static Money operator +(Money a, Money b)
    {
        try { return new Money(checked(a._vnd + b._vnd)); }
        catch (OverflowException) { throw new DomainException("Money: tràn số khi cộng"); }
    }

    // Không có operator -: phép trừ tiền có hai nghĩa, người gọi phải chọn tên.
    public Money CheckedSub(Money other)
    {
        if (_vnd < other._vnd) throw new DomainException("Money: trừ ra số âm");
        return new Money(_vnd - other._vnd);
    }

    public Money SubFloorZero(Money other) => _vnd < other._vnd ? Zero : new Money(_vnd - other._vnd);

    public Money Times(int factor)
    {
        if (factor < 0) throw new DomainException("Money: hệ số nhân âm");
        try { return new Money(checked(_vnd * factor)); }
        catch (OverflowException) { throw new DomainException("Money: tràn số khi nhân"); }
    }

    public bool Equals(Money other) => _vnd == other._vnd;
    public override bool Equals(object? obj) => obj is Money other && Equals(other);
    public override int GetHashCode() => _vnd.GetHashCode();
    public int CompareTo(Money other) => _vnd.CompareTo(other._vnd);

    public static bool operator ==(Money a, Money b) => a.Equals(b);
    public static bool operator !=(Money a, Money b) => !a.Equals(b);
    public static bool operator <(Money a, Money b) => a._vnd < b._vnd;
    public static bool operator >(Money a, Money b) => a._vnd > b._vnd;
    public static bool operator <=(Money a, Money b) => a._vnd <= b._vnd;
    public static bool operator >=(Money a, Money b) => a._vnd >= b._vnd;

    public override string ToString() => $"{_vnd}đ";
}
