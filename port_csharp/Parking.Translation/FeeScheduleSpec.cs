namespace Parking.Translation;

/// <summary>
/// Dữ liệu đầu vào để tạo FeeSchedule, dịch từ parking::FeeScheduleSpec (C++).
/// Không có cam kết riêng: FeeSchedule kiểm tra khi nhận.
/// Giá trị mặc định = biểu phí của trường (README Mục 3.2).
/// Là record nên tạo biến thể bằng "with": new FeeScheduleSpec() with { Version = 2, MotorbikeFee = new Money(5000) }.
/// </summary>
public sealed record FeeScheduleSpec
{
    public int Version { get; init; } = 1;
    public Money BicycleFee { get; init; } = new(1_000);
    public Money MotorbikeFee { get; init; } = new(4_000);
    public Money CarFee { get; init; } = new(20_000);
    public Money MonthlyFee { get; init; } = new(50_000);
    public Money OvernightFee { get; init; } = new(50_000);
    public Money LostCardPenalty { get; init; } = new(50_000);
    public Money ReissueFee { get; init; } = new(20_000);
    public TimeOnly GateCloseTime { get; init; } = new(22, 0, 0);
}
