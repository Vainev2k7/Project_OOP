namespace Parking.Translation;

/// <summary>Dữ liệu đầu vào tạo <see cref="FeeSchedule"/>; giá trị mặc định = biểu phí README Mục 3.2.</summary>
public sealed class FeeScheduleSpec
{
    public int Version { get; init; } = 1;
    public Money BicycleFee { get; init; } = new(1000);
    public Money MotorbikeFee { get; init; } = new(4000);
    public Money CarFee { get; init; } = new(20000);
    public Money MonthlyFee { get; init; } = new(50000);
    public Money OvernightFee { get; init; } = new(50000);
    public Money LostCardPenalty { get; init; } = new(50000);
    public Money ReissueFee { get; init; } = new(20000);
    public TimeOnly GateCloseTime { get; init; } = new(22, 0, 0);
}

/// <summary>
/// Dịch từ parking::FeeSchedule. CAM KẾT: Version >= 1; đủ giá 3 loại xe; mọi khoản >= 0 (do Money);
/// bất biến (chỉ get); so sánh theo giá trị. Là class (không phải struct/record) để không có default(T)
/// hay "with" bỏ qua kiểm tra. Thời gian tính tới giây, giờ địa phương như bản C++.
/// </summary>
public sealed class FeeSchedule : IEquatable<FeeSchedule>
{
    public int Version { get; }
    public Money MonthlyFee { get; }
    public Money OvernightFee { get; }
    public Money LostCardPenalty { get; }
    public Money ReissueFee { get; }
    public TimeOnly GateCloseTime { get; }

    private readonly Money _bicycleFee;
    private readonly Money _motorbikeFee;
    private readonly Money _carFee;

    public FeeSchedule(FeeScheduleSpec spec)
    {
        ArgumentNullException.ThrowIfNull(spec);
        if (spec.Version < 1) throw new DomainError("FeeSchedule: phiên bản phải >= 1");
        Version = spec.Version;
        _bicycleFee = spec.BicycleFee;
        _motorbikeFee = spec.MotorbikeFee;
        _carFee = spec.CarFee;
        MonthlyFee = spec.MonthlyFee;
        OvernightFee = spec.OvernightFee;
        LostCardPenalty = spec.LostCardPenalty;
        ReissueFee = spec.ReissueFee;
        GateCloseTime = spec.GateCloseTime;
    }

    public Money TicketFeeFor(VehicleType type) => type switch
    {
        VehicleType.Bicycle => _bicycleFee,
        VehicleType.Motorbike => _motorbikeFee,
        VehicleType.Car => _carFee,
        _ => throw new DomainError("FeeSchedule: loại xe không hợp lệ")
    };

    private static DateTime ToSeconds(DateTime t) => new(t.Ticks - t.Ticks % TimeSpan.TicksPerSecond, t.Kind);

    /// <summary>Nhận xe khi giờ trong ngày &lt;= giờ đóng cổng (22:00:00 được nhận, 22:00:01 bị chặn).</summary>
    public bool IsEntryAllowed(DateTime at) => TimeOnly.FromDateTime(ToSeconds(at)) <= GateCloseTime;

    /// <summary>Số mốc đóng cổng M thỏa entry &lt;= M &lt; exit.</summary>
    public int CountOvernights(DateTime entryTime, DateTime exitTime)
    {
        DateTime entry = ToSeconds(entryTime);
        DateTime exit = ToSeconds(exitTime);
        if (exit < entry) throw new DomainError("FeeSchedule: giờ ra trước giờ vào");

        int nights = 0;
        for (DateTime day = entry.Date; day <= exit.Date; day = day.AddDays(1))
        {
            DateTime mark = day + GateCloseTime.ToTimeSpan();
            if (entry <= mark && mark < exit) nights++;
        }

        return nights;
    }

    public bool Equals(FeeSchedule? o) =>
        o is not null && Version == o.Version && _bicycleFee == o._bicycleFee && _motorbikeFee == o._motorbikeFee &&
        _carFee == o._carFee && MonthlyFee == o.MonthlyFee && OvernightFee == o.OvernightFee &&
        LostCardPenalty == o.LostCardPenalty && ReissueFee == o.ReissueFee && GateCloseTime == o.GateCloseTime;

    public override bool Equals(object? obj) => Equals(obj as FeeSchedule);

    public override int GetHashCode() => HashCode.Combine(
        HashCode.Combine(Version, _bicycleFee, _motorbikeFee, _carFee),
        MonthlyFee, OvernightFee, LostCardPenalty, ReissueFee, GateCloseTime);

    public static bool operator ==(FeeSchedule? a, FeeSchedule? b) => a is null ? b is null : a.Equals(b);
    public static bool operator !=(FeeSchedule? a, FeeSchedule? b) => !(a == b);
}
