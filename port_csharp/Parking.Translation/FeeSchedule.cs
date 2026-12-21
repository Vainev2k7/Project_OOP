namespace Parking.Translation;

/// <summary>
/// Biểu phí, dịch từ parking::FeeSchedule (C++).
/// CAM KẾT:
/// - Version &gt;= 1; kiểm tra ở constructor.
/// - Có đủ giá thẻ lượt cho 3 loại xe; mọi khoản phí &gt;= 0 (do kiểu Money bảo đảm).
/// - Giờ đóng cổng tròn giây, trong [00:00:00, 23:59:59] (TimeOnly + kiểm tra phần lẻ giây).
/// - Bất biến: sealed class (không phải record) nên không có "with"; đổi giá = tạo FeeSchedule mới từ spec mới.
/// - So sánh theo giá trị: Equals/==/!= so mọi trường.
/// Thời điểm (DateTime) được làm tròn xuống tới giây trước khi so, để khớp C++ (DateTime của C++ chỉ tới giây).
/// </summary>
public sealed class FeeSchedule : IEquatable<FeeSchedule>
{
    private readonly Money[] _ticketFees;   // chỉ số = (int)VehicleType; không bao giờ trả mảng ra ngoài

    public FeeSchedule(FeeScheduleSpec spec)
    {
        ArgumentNullException.ThrowIfNull(spec);
        if (spec.Version < 1) throw new DomainException("FeeSchedule: phiên bản phải >= 1");
        if (spec.GateCloseTime.Ticks % TimeSpan.TicksPerSecond != 0)
            throw new DomainException("FeeSchedule: giờ đóng cổng phải tròn giây");

        Version = spec.Version;
        _ticketFees = new[] { spec.BicycleFee, spec.MotorbikeFee, spec.CarFee };
        MonthlyFee = spec.MonthlyFee;
        OvernightFee = spec.OvernightFee;
        LostCardPenalty = spec.LostCardPenalty;
        ReissueFee = spec.ReissueFee;
        GateCloseTime = spec.GateCloseTime;
    }

    public int Version { get; }
    public Money MonthlyFee { get; }
    public Money OvernightFee { get; }
    public Money LostCardPenalty { get; }
    public Money ReissueFee { get; }
    public TimeOnly GateCloseTime { get; }

    public Money TicketFeeFor(VehicleType type) => _ticketFees[(int)type];

    // Nhận xe khi giờ trong ngày <= giờ đóng cổng (22:00:00 được nhận, 22:00:01 bị chặn).
    public bool IsEntryAllowed(DateTime at)
    {
        var t = TruncateToSecond(at);
        return new TimeOnly(t.Hour, t.Minute, t.Second) <= GateCloseTime;
    }

    // Số mốc đóng cổng M thoả entry <= M < exit. Ném DomainException nếu exit < entry.
    public int CountOvernights(DateTime entryTime, DateTime exitTime)
    {
        var entry = TruncateToSecond(entryTime);
        var exit = TruncateToSecond(exitTime);
        if (exit < entry) throw new DomainException("FeeSchedule: giờ ra trước giờ vào");

        int nights = 0;
        for (var day = entry.Date; day <= exit.Date; day = day.AddDays(1))
        {
            var mark = day + GateCloseTime.ToTimeSpan();   // mỗi ngày đúng một mốc đóng cổng
            if (entry <= mark && mark < exit) nights++;
        }
        return nights;
    }

    public bool Equals(FeeSchedule? other) =>
        other is not null &&
        Version == other.Version &&
        _ticketFees.AsSpan().SequenceEqual(other._ticketFees) &&
        MonthlyFee == other.MonthlyFee &&
        OvernightFee == other.OvernightFee &&
        LostCardPenalty == other.LostCardPenalty &&
        ReissueFee == other.ReissueFee &&
        GateCloseTime == other.GateCloseTime;

    public override bool Equals(object? obj) => Equals(obj as FeeSchedule);

    public override int GetHashCode()
    {
        var h = new HashCode();
        h.Add(Version);
        foreach (var fee in _ticketFees) h.Add(fee);
        h.Add(MonthlyFee);
        h.Add(OvernightFee);
        h.Add(LostCardPenalty);
        h.Add(ReissueFee);
        h.Add(GateCloseTime);
        return h.ToHashCode();
    }

    public static bool operator ==(FeeSchedule? a, FeeSchedule? b) => a is null ? b is null : a.Equals(b);
    public static bool operator !=(FeeSchedule? a, FeeSchedule? b) => !(a == b);

    private static DateTime TruncateToSecond(DateTime t) => new(t.Ticks - t.Ticks % TimeSpan.TicksPerSecond, t.Kind);
}
