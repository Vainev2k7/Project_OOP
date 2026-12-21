using Parking.Translation;
using Xunit;

namespace Parking.Translation.Tests;

// Cùng dữ liệu với tests/test_quy_fee.cpp (C++).
public class FeeScheduleTests
{
    private static readonly FeeSchedule Fee = new(new FeeScheduleSpec());   // biểu phí mặc định
    private static readonly DateTime In2155 = new(2026, 12, 16, 21, 55, 0);

    // ===== Hợp lệ: đọc đúng biểu phí README Mục 3.2 =====
    [Fact]
    public void BieuPhiMacDinh()
    {
        Assert.Equal(1, Fee.Version);
        Assert.Equal(1_000, Fee.TicketFeeFor(VehicleType.Bicycle).Vnd);
        Assert.Equal(4_000, Fee.TicketFeeFor(VehicleType.Motorbike).Vnd);
        Assert.Equal(20_000, Fee.TicketFeeFor(VehicleType.Car).Vnd);
        Assert.Equal(50_000, Fee.MonthlyFee.Vnd);
        Assert.Equal(50_000, Fee.OvernightFee.Vnd);
        Assert.Equal(50_000, Fee.LostCardPenalty.Vnd);
        Assert.Equal(20_000, Fee.ReissueFee.Vnd);
        Assert.Equal(new TimeOnly(22, 0, 0), Fee.GateCloseTime);
    }

    // ===== Biên: mốc đóng cổng (D3 ca #3) =====
    [Theory]
    [InlineData(21, 59, 59, true)]
    [InlineData(22, 0, 0, true)]    // 22:00:00 được nhận
    [InlineData(22, 0, 1, false)]   // 22:00:01 bị chặn
    [InlineData(0, 0, 0, true)]
    public void MocDongCong(int h, int m, int s, bool allowed)
    {
        Assert.Equal(allowed, Fee.IsEntryAllowed(new DateTime(2026, 12, 16, h, m, s)));
    }

    [Fact]
    public void PhanLeGiayBiBoQua()   // khác C++: DateTime C# có phần lẻ giây, ta làm tròn xuống cho khớp
    {
        Assert.True(Fee.IsEntryAllowed(new DateTime(2026, 12, 16, 22, 0, 0).AddMilliseconds(500)));
    }

    // ===== Biên: đếm đêm (D3 ca #10), vào 21:55 ngày 16 =====
    [Fact]
    public void DemDem()
    {
        Assert.Equal(0, Fee.CountOvernights(In2155, new DateTime(2026, 12, 16, 22, 0, 0)));   // mốc == exit: không tính
        Assert.Equal(1, Fee.CountOvernights(In2155, new DateTime(2026, 12, 16, 22, 0, 1)));
        Assert.Equal(2, Fee.CountOvernights(In2155, new DateTime(2026, 12, 17, 22, 0, 1)));
        Assert.Equal(1, Fee.CountOvernights(new DateTime(2026, 12, 16, 22, 0, 0), new DateTime(2026, 12, 16, 22, 0, 1))); // entry == mốc: tính
        Assert.Equal(0, Fee.CountOvernights(new DateTime(2026, 12, 16, 8, 0, 0), new DateTime(2026, 12, 16, 17, 0, 0)));
        Assert.Equal(0, Fee.CountOvernights(In2155, In2155));
        Assert.Equal(3, Fee.CountOvernights(new DateTime(2024, 2, 27, 21, 0, 0), new DateTime(2024, 3, 1, 21, 0, 0))); // qua 29/02
        Assert.Throws<DomainException>(() => Fee.CountOvernights(new DateTime(2026, 12, 16, 22, 0, 1), In2155));
    }

    [Fact]
    public void GioDongCongLaDuLieu()
    {
        var early = new FeeSchedule(new FeeScheduleSpec { GateCloseTime = new TimeOnly(21, 0, 0) });
        Assert.False(early.IsEntryAllowed(new DateTime(2026, 12, 16, 21, 0, 1)));
        Assert.Equal(1, early.CountOvernights(new DateTime(2026, 12, 16, 20, 0, 0), new DateTime(2026, 12, 16, 21, 30, 0)));
    }

    // ===== Cố tình vi phạm =====
    [Fact]
    public void ViPham()
    {
        Assert.Throws<DomainException>(() => new FeeSchedule(new FeeScheduleSpec { Version = 0 }));
        Assert.Throws<DomainException>(() => new FeeScheduleSpec { CarFee = new Money(-1) });   // chặn ngay ở Money
        Assert.Throws<DomainException>(() =>
            new FeeSchedule(new FeeScheduleSpec { GateCloseTime = new TimeOnly(22, 0, 0, 500) }));
        Assert.Throws<ArgumentNullException>(() => new FeeSchedule(null!));
    }

    // ===== == và != =====
    [Fact]
    public void SoSanhTheoGiaTri()
    {
        var same = new FeeSchedule(new FeeScheduleSpec());
        Assert.True(same == Fee);
        Assert.Equal(Fee.GetHashCode(), same.GetHashCode());
        var v2 = new FeeSchedule(new FeeScheduleSpec() with { Version = 2, MotorbikeFee = new Money(5_000) });
        Assert.True(v2 != Fee);
        Assert.False(Fee == null);
    }

    // ===== Mô phỏng snapshot (D3 ca #9): đổi giá không ảnh hưởng lượt đã vào =====
    [Fact]
    public void Snapshot()
    {
        var current = new FeeSchedule(new FeeScheduleSpec());
        var snapshot = current;   // khác C++: class C# là kiểu tham chiếu, đây là CÙNG đối tượng, không phải bản sao
        current = new FeeSchedule(new FeeScheduleSpec { Version = 2, MotorbikeFee = new Money(5_000) });
        // Vẫn an toàn vì FeeSchedule bất biến: "đổi giá" luôn tạo đối tượng mới, đối tượng cũ không bị sửa.
        Assert.Equal(4_000, snapshot.TicketFeeFor(VehicleType.Motorbike).Vnd);
        Assert.Equal(1, snapshot.Version);
        Assert.Equal(5_000, current.TicketFeeFor(VehicleType.Motorbike).Vnd);
        Assert.Equal(2, current.Version);
    }
}
