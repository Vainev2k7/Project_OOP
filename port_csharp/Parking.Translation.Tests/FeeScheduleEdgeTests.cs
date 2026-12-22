using Parking.Translation;
using Xunit;

namespace Parking.Translation.Tests;

/// <summary>
/// Bộ test mở rộng cho FeeSchedule / FeeScheduleSpec: ràng buộc, biên giờ đóng cổng, đếm đêm, ngoại lệ,
/// equality, bất biến, ràng buộc kiểu. Đối chiếu README 3.2: nhận xe khi giờ &lt;= 22:00:00;
/// số đêm = số mốc M thỏa entry &lt;= M &lt; exit.
/// </summary>
public class FeeScheduleEdgeTests
{
    private static readonly FeeSchedule Fee = new(new FeeScheduleSpec());

    private static DateTime D(int day, int h, int m, int s) => new(2026, 12, day, h, m, s);

    private static FeeSchedule WithGate(int h, int m, int s) =>
        new(new FeeScheduleSpec { GateCloseTime = new TimeOnly(h, m, s) });

    // ===================== 1. Biểu phí mặc định & tùy chỉnh =====================
    [Theory]
    [InlineData(VehicleType.Bicycle, 1_000L)]
    [InlineData(VehicleType.Motorbike, 4_000L)]
    [InlineData(VehicleType.Car, 20_000L)]
    public void GiaVeMacDinh(VehicleType type, long vnd) => Assert.Equal(vnd, Fee.TicketFeeFor(type).Vnd);

    [Fact]
    public void CacKhoanPhiMacDinh_KhopReadme()
    {
        Assert.Equal(50_000, Fee.MonthlyFee.Vnd);
        Assert.Equal(50_000, Fee.OvernightFee.Vnd);
        Assert.Equal(50_000, Fee.LostCardPenalty.Vnd);
        Assert.Equal(20_000, Fee.ReissueFee.Vnd);
        Assert.Equal(new TimeOnly(22, 0, 0), Fee.GateCloseTime);
        Assert.Equal(1, Fee.Version);
    }

    [Fact]
    public void GiaVeTuyChinh_KhongLanSangLoaiXeKhac()
    {
        var fee = new FeeSchedule(new FeeScheduleSpec { CarFee = new Money(30_000) });
        Assert.Equal(30_000, fee.TicketFeeFor(VehicleType.Car).Vnd);
        Assert.Equal(4_000, fee.TicketFeeFor(VehicleType.Motorbike).Vnd);
    }

    [Fact]
    public void MoiKhoanPhiBang0_VanHopLe()   // biên: phí >= 0, miễn phí toàn bộ vẫn hợp lệ
    {
        var free = new FeeSchedule(new FeeScheduleSpec
        {
            BicycleFee = Money.Zero, MotorbikeFee = Money.Zero, CarFee = Money.Zero, MonthlyFee = Money.Zero,
            OvernightFee = Money.Zero, LostCardPenalty = Money.Zero, ReissueFee = Money.Zero,
        });
        Assert.Equal(0, free.TicketFeeFor(VehicleType.Car).Vnd);
    }

    // ===================== 2. Version & spec =====================
    [Theory]
    [InlineData(1)]
    [InlineData(int.MaxValue)]
    public void Version_HopLe(int v) => Assert.Equal(v, new FeeSchedule(new FeeScheduleSpec { Version = v }).Version);

    [Theory]
    [InlineData(0)]
    [InlineData(-1)]
    [InlineData(int.MinValue)]
    public void Version_Nho1_NemDomainError(int v) =>
        Assert.Throws<DomainError>(() => new FeeSchedule(new FeeScheduleSpec { Version = v }));

    [Fact]
    public void SpecNull_NemArgumentNullException() => Assert.Throws<ArgumentNullException>(() => new FeeSchedule(null!));

    [Fact]
    public void SpecPhiAm_BiChanTaiMoney() =>   // phí âm không thể tồn tại để truyền vào spec
        Assert.Throws<DomainError>(() => new FeeScheduleSpec { OvernightFee = new Money(-50_000) });

    // ===================== 3. Giờ đóng cổng phải tròn giây =====================
    [Theory]
    [InlineData(0, 0, 0)]
    [InlineData(23, 59, 59)]
    public void GioDongCong_TronGiay_HopLe(int h, int m, int s) =>
        Assert.Equal(new TimeOnly(h, m, s), WithGate(h, m, s).GateCloseTime);

    [Theory]
    [InlineData(1L)]            // lệch 1 tick (100 ns)
    [InlineData(5_000_000L)]    // lệch 0,5 giây
    public void GioDongCong_CoPhanLeGiay_NemDomainError(long extraTicks) =>
        Assert.Throws<DomainError>(() => new FeeSchedule(new FeeScheduleSpec
        {
            GateCloseTime = new TimeOnly(new TimeOnly(22, 0, 0).Ticks + extraTicks),
        }));

    // ===================== 4. IsEntryAllowed — mốc 22:00:00 (D3 ca #3) =====================
    [Theory]
    [InlineData(21, 59, 59, true)]
    [InlineData(22, 0, 0, true)]       // đúng mốc: được nhận
    [InlineData(22, 0, 1, false)]      // qua mốc 1 giây: chặn
    [InlineData(23, 59, 59, false)]
    public void NhanXe_TheoMoc22h(int h, int m, int s, bool allowed) =>
        Assert.Equal(allowed, Fee.IsEntryAllowed(D(16, h, m, s)));

    [Fact]
    public void NhanXe_PhanLeGiayTaiMoc_VanDuocNhan() =>   // làm tròn xuống tới giây cho khớp C++
        Assert.True(Fee.IsEntryAllowed(D(16, 22, 0, 0).AddMilliseconds(999)));

    [Fact]
    public void GioDongCong0h_ChiNhanDungNuaDem()
    {
        var midnight = WithGate(0, 0, 0);
        Assert.True(midnight.IsEntryAllowed(D(16, 0, 0, 0)));
        Assert.False(midnight.IsEntryAllowed(D(16, 0, 0, 1)));
    }

    [Theory]
    [InlineData(21, 0, 0, true)]
    [InlineData(21, 0, 1, false)]
    public void GioDongCongTuyChinh21h(int h, int m, int s, bool allowed) =>
        Assert.Equal(allowed, WithGate(21, 0, 0).IsEntryAllowed(D(16, h, m, s)));

    // ===================== 5. CountOvernights — mốc entry <= M < exit (D3 ca #10) =====================
    [Theory]
    [InlineData(16, 21, 55, 0, 16, 22, 0, 0, 0)]    // ra đúng mốc: không tính
    [InlineData(16, 21, 55, 0, 16, 22, 0, 1, 1)]    // ra sau mốc 1 giây: 1 đêm
    [InlineData(16, 21, 55, 0, 17, 22, 0, 1, 2)]
    [InlineData(16, 22, 0, 0, 16, 22, 0, 1, 1)]     // vào đúng mốc: mốc đó được tính
    [InlineData(16, 22, 0, 1, 17, 22, 0, 0, 0)]     // vào sau mốc 16, ra đúng mốc 17
    [InlineData(16, 8, 0, 0, 16, 17, 0, 0, 0)]      // gửi trong ngày
    [InlineData(16, 23, 0, 0, 17, 8, 0, 0, 0)]      // vào sau mốc, ra sáng hôm sau
    [InlineData(1, 0, 0, 0, 31, 23, 59, 59, 31)]    // cả tháng 12
    public void DemDem_TheoMoc(int d1, int h1, int m1, int s1, int d2, int h2, int m2, int s2, int nights) =>
        Assert.Equal(nights, Fee.CountOvernights(D(d1, h1, m1, s1), D(d2, h2, m2, s2)));

    [Fact]
    public void DemDem_QuaGiaoThua() =>
        Assert.Equal(2, Fee.CountOvernights(new DateTime(2026, 12, 31, 21, 0, 0), new DateTime(2027, 1, 1, 23, 0, 0)));

    [Fact]
    public void DemDem_Qua29Thang2NamNhuan() =>
        Assert.Equal(3, Fee.CountOvernights(new DateTime(2024, 2, 27, 21, 0, 0), new DateTime(2024, 3, 1, 21, 0, 0)));

    [Fact]
    public void DemDem_QuaCuoiThang2NamThuong() =>
        Assert.Equal(2, Fee.CountOvernights(new DateTime(2026, 2, 27, 21, 0, 0), new DateTime(2026, 3, 1, 21, 0, 0)));

    [Fact]
    public void DemDem_PhanLeGiayTaiMoc_KhongTinh() =>   // 22:00:00.5 làm tròn thành 22:00:00 = mốc
        Assert.Equal(0, Fee.CountOvernights(D(16, 21, 0, 0), D(16, 22, 0, 0).AddMilliseconds(500)));

    [Fact]
    public void DemDem_VaoRaCungGiayKhacPhanLe_KhongNem()   // cùng giây sau khi làm tròn: coi là bằng nhau
    {
        var entry = D(16, 10, 0, 0).AddMilliseconds(900);
        var exit = D(16, 10, 0, 0).AddMilliseconds(100);
        Assert.Equal(0, Fee.CountOvernights(entry, exit));
    }

    [Fact]
    public void DemDem_GioDongCongTuyChinh() =>
        Assert.Equal(1, WithGate(21, 0, 0).CountOvernights(D(16, 20, 0, 0), D(16, 21, 30, 0)));

    [Theory]
    [InlineData(16, 22, 0, 1, 16, 22, 0, 0)]     // ra trước vào 1 giây
    public void DemDem_RaTruocVao_NemDomainError(int d1, int h1, int m1, int s1, int d2, int h2, int m2, int s2) =>
        Assert.Throws<DomainError>(() => Fee.CountOvernights(D(d1, h1, m1, s1), D(d2, h2, m2, s2)));

    [Fact]
    public void DemDem_NhanPhiQuaDem_KhopReadme()   // vào 21:55, ra 22:00:01 hôm sau: 2 đêm = 100.000đ
    {
        int nights = Fee.CountOvernights(D(16, 21, 55, 0), D(17, 22, 0, 1));
        Assert.Equal(100_000, Fee.OvernightFee.Times(nights).Vnd);
    }

    // ===================== 6. Equality & HashCode =====================
    [Fact]
    public void CungSpec_BangNhau()
    {
        var a = new FeeSchedule(new FeeScheduleSpec());
        var b = new FeeSchedule(new FeeScheduleSpec());
        Assert.True(a == b);
        Assert.True(a.Equals(b));
        Assert.False(a != b);
        Assert.Equal(a.GetHashCode(), b.GetHashCode());
    }

    [Fact]
    public void KhacMotTruongBatKy_KhongBang()   // mỗi trường trong 9 trường đều tham gia so sánh
    {
        var spec = new FeeScheduleSpec();
        var variants = new[]
        {
            spec with { Version = 2 },
            spec with { BicycleFee = new Money(1_001) },
            spec with { MotorbikeFee = new Money(4_001) },
            spec with { CarFee = new Money(20_001) },
            spec with { MonthlyFee = new Money(50_001) },
            spec with { OvernightFee = new Money(50_001) },
            spec with { LostCardPenalty = new Money(50_001) },
            spec with { ReissueFee = new Money(20_001) },
            spec with { GateCloseTime = new TimeOnly(22, 0, 1) },
        };
        for (int i = 0; i < variants.Length; i++)
            Assert.True(new FeeSchedule(variants[i]) != Fee, $"Trường thứ {i} không tham gia so sánh");
    }

    [Fact]
    public void Equals_VoiNullVaKhacKieu_False()
    {
        FeeSchedule fee = new(new FeeScheduleSpec());
        FeeSchedule? none = null;
        Assert.False(fee.Equals(none));
        Assert.False(fee.Equals((object)"FeeSchedule"));
        Assert.False(fee == none);
        Assert.False(none == fee);
    }

    [Fact]
    public void HashSet_LoaiTrungTheoGiaTri()
    {
        var set = new HashSet<FeeSchedule> { new(new FeeScheduleSpec()), new(new FeeScheduleSpec()) };
        Assert.Single(set);
    }

    // ===================== 7. Bất biến & snapshot (D3 ca #9) =====================
    [Fact]
    public void TaoSpecMoiBangWith_KhongAnhHuongBieuPhiCu()
    {
        var spec = new FeeScheduleSpec();
        var fee = new FeeSchedule(spec);
        _ = spec with { MotorbikeFee = new Money(9_000) };
        Assert.Equal(4_000, fee.TicketFeeFor(VehicleType.Motorbike).Vnd);
    }

    [Fact]
    public void Snapshot_DoiGiaKhongAnhHuongLuotDaVao()
    {
        var current = new FeeSchedule(new FeeScheduleSpec());
        var snapshot = current;
        current = new FeeSchedule(new FeeScheduleSpec { Version = 2, MotorbikeFee = new Money(5_000) });
        Assert.Equal(4_000, snapshot.TicketFeeFor(VehicleType.Motorbike).Vnd);
        Assert.Equal(5_000, current.TicketFeeFor(VehicleType.Motorbike).Vnd);
    }

    // ===================== 8. Ràng buộc kiểu (README Mục 4: sealed class, chặn with) =====================
    [Fact]
    public void LaSealedClass()
    {
        Assert.True(typeof(FeeSchedule).IsClass);
        Assert.True(typeof(FeeSchedule).IsSealed);
    }

    [Fact]
    public void KhongPhaiRecord_NenKhongCoWith() =>   // record sinh phương thức <Clone>$ để hỗ trợ "with"
        Assert.Null(typeof(FeeSchedule).GetMethod("<Clone>$"));

    [Fact]
    public void KhongCoSetterCongKhai() =>
        Assert.DoesNotContain(typeof(FeeSchedule).GetProperties(), p => p.SetMethod is { IsPublic: true });

    [Fact]
    public void KhongLoMangGiaVeRaNgoai() =>
        Assert.DoesNotContain(typeof(FeeSchedule).GetProperties(), p => p.PropertyType.IsArray);
}
