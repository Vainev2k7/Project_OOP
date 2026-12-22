namespace Parking.Translation;

/// <summary>Dịch từ parking::PricingContext. Fee là biểu phí lúc vào của chính lượt gửi; không nhận null.</summary>
public sealed class PricingContext
{
    public VehicleType VehicleType { get; }
    public DateTime EntryTime { get; }
    public DateTime ExitTime { get; }
    public FeeSchedule Fee { get; }

    public PricingContext(VehicleType vehicleType, DateTime entryTime, DateTime exitTime, FeeSchedule fee)
    {
        ArgumentNullException.ThrowIfNull(fee);
        VehicleType = vehicleType;
        EntryTime = entryTime;
        ExitTime = exitTime;
        Fee = fee;
    }
}

/// <summary>Hợp đồng (D3 §5.2): không đổi trạng thái; trả Money &gt;= 0.</summary>
public interface IPricingPolicy
{
    string Key { get; }
    Money BaseFee(PricingContext context);
}

/// <summary>Thẻ lượt: giá cố định theo loại xe.</summary>
public sealed class TicketPricingPolicy : IPricingPolicy
{
    public string Key => "ticket";

    public Money BaseFee(PricingContext context)
    {
        ArgumentNullException.ThrowIfNull(context);
        return context.Fee.TicketFeeFor(context.VehicleType);
    }
}
