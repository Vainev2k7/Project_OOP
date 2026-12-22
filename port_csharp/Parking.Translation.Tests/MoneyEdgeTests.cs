using System.Runtime.CompilerServices;
using Parking.Translation;
using Xunit;

namespace Parking.Translation.Tests;

/// <summary>
/// Bộ test mở rộng cho Money: ràng buộc (cam kết), biên, ngoại lệ, phép tính, so sánh, ngữ nghĩa giá trị.
/// Đối chiếu cam kết của parking::Money (C++): vnd >= 0, bất biến, không tràn ngầm, không có phép trừ mơ hồ.
/// </summary>
public class MoneyEdgeTests
{
    // ===================== 1. Constructor: hợp lệ & biên =====================
    [Theory]
    [InlineData(0L)]
    [InlineData(long.MaxValue)]
    public void TaoHopLe_GiuDungGiaTri(long vnd) => Assert.Equal(vnd, new Money(vnd).Vnd);

    // ===================== 2. Constructor: cố tình vi phạm =====================
    [Theory]
    [InlineData(-1L)]
    [InlineData(long.MinValue)]
    public void TaoAm_NemDomainError(long vnd) => Assert.Throws<DomainError>(() => new Money(vnd));

    [Fact]
    public void Default_LaKhongDongHopLe()   // khác C++: struct C# luôn có default, và nó vẫn thỏa cam kết
    {
        Money m = default;
        Assert.Equal(0, m.Vnd);
        Assert.Equal(Money.Zero, m);
    }

    // ===================== 3. Phép cộng =====================
    [Theory]
    [InlineData(0L, 0L, 0L)]
    [InlineData(4_000L, 50_000L, 54_000L)]
    [InlineData(long.MaxValue - 1, 1L, long.MaxValue)]   // vừa chạm MAX
    public void Cong_DungKetQua(long a, long b, long expected) =>
        Assert.Equal(expected, (new Money(a) + new Money(b)).Vnd);

    [Theory]
    [InlineData(long.MaxValue, 1L)]
    [InlineData(long.MaxValue / 2 + 1, long.MaxValue / 2 + 1)]
    public void Cong_Tran_NemDomainError(long a, long b) =>
        Assert.Throws<DomainError>(() => new Money(a) + new Money(b));

    [Fact]
    public void Cong_GiaoHoan_VaKetHop()
    {
        Assert.Equal(new Money(4_000) + new Money(50_000), new Money(50_000) + new Money(4_000));
        Assert.Equal((new Money(1) + new Money(2)) + new Money(3), new Money(1) + (new Money(2) + new Money(3)));
    }

    [Fact]
    public void Cong_KhongSuaToanHang()   // bất biến: trả Money mới
    {
        var a = new Money(4_000);
        _ = a + new Money(1_000);
        Assert.Equal(4_000, a.Vnd);
    }

    // ===================== 4. CheckedSub (thiếu tiền là lỗi) =====================
    [Theory]
    [InlineData(10_000L, 4_000L, 6_000L)]
    [InlineData(4_000L, 4_000L, 0L)]        // biên: trừ bằng nhau ra 0
    [InlineData(long.MaxValue, long.MaxValue, 0L)]
    public void CheckedSub_DungKetQua(long a, long b, long expected) =>
        Assert.Equal(expected, new Money(a).CheckedSub(new Money(b)).Vnd);

    [Theory]
    [InlineData(3_000L, 10_000L)]
    [InlineData(4_000L, 4_001L)]            // biên: thiếu đúng 1đ
    public void CheckedSub_RaAm_NemDomainError(long a, long b) =>
        Assert.Throws<DomainError>(() => new Money(a).CheckedSub(new Money(b)));

    // ===================== 5. SubFloorZero (chạm sàn 0) =====================
    [Theory]
    [InlineData(3_000L, 10_000L, 0L)]
    [InlineData(10_000L, 3_000L, 7_000L)]
    [InlineData(5L, 5L, 0L)]
    [InlineData(0L, long.MaxValue, 0L)]
    public void SubFloorZero_DungKetQua(long a, long b, long expected) =>
        Assert.Equal(expected, new Money(a).SubFloorZero(new Money(b)).Vnd);

    // ===================== 6. Times (phí qua đêm × số đêm) =====================
    [Theory]
    [InlineData(50_000L, 0, 0L)]
    [InlineData(50_000L, 3, 150_000L)]
    [InlineData(0L, int.MaxValue, 0L)]
    [InlineData(1L, int.MaxValue, 2_147_483_647L)]
    public void Times_DungKetQua(long vnd, int factor, long expected) =>
        Assert.Equal(expected, new Money(vnd).Times(factor).Vnd);

    [Theory]
    [InlineData(-1)]
    [InlineData(int.MinValue)]
    public void Times_HeSoAm_NemDomainError(int factor) =>
        Assert.Throws<DomainError>(() => new Money(50_000).Times(factor));

    [Fact]
    public void Times_HeSoAm_TrenZeroVanNem() =>   // kiểm tra hệ số trước, kể cả khi tiền là 0
        Assert.Throws<DomainError>(() => Money.Zero.Times(-1));

    [Theory]
    [InlineData(long.MaxValue / 2 + 1, 2)]
    [InlineData(long.MaxValue / int.MaxValue + 1, int.MaxValue)]
    public void Times_Tran_NemDomainError(long vnd, int factor) =>
        Assert.Throws<DomainError>(() => new Money(vnd).Times(factor));

    // ===================== 7. Equality =====================
    [Theory]
    [InlineData(4_000L, 4_000L, true)]
    [InlineData(4_000L, 5_000L, false)]
    [InlineData(long.MaxValue, long.MaxValue - 1, false)]
    public void ToanTuBang_VaKhac_NhatQuan(long a, long b, bool equal)
    {
        Assert.Equal(equal, new Money(a) == new Money(b));
        Assert.Equal(!equal, new Money(a) != new Money(b));
        Assert.Equal(equal, new Money(a).Equals(new Money(b)));
    }

    [Fact]
    public void EqualsObject_Null_False() => Assert.False(new Money(4_000).Equals(null));

    [Fact]
    public void EqualsObject_KhacKieu_False() => Assert.False(new Money(4_000).Equals((object)4_000L));   // long 4000 không phải Money

    [Fact]
    public void HashCode_BangNhauKhiGiaTriBangNhau() =>
        Assert.Equal(new Money(54_000).GetHashCode(), (new Money(4_000) + new Money(50_000)).GetHashCode());

    [Fact]
    public void HashSet_LoaiTrungTheoGiaTri()
    {
        var set = new HashSet<Money> { new(1_000), new(1_000), new(2_000) };
        Assert.Equal(2, set.Count);
    }

    // ===================== 8. Thứ tự (IComparable) =====================
    [Theory]
    [InlineData(1_000L, 2_000L, -1)]
    [InlineData(3_000L, 2_000L, 1)]
    public void CompareTo_DungDau(long a, long b, int sign) =>
        Assert.Equal(sign, Math.Sign(new Money(a).CompareTo(new Money(b))));

    [Theory]
    [InlineData(1_000L, 2_000L)]
    [InlineData(long.MaxValue - 1, long.MaxValue)]
    public void ToanTuSoSanh_NhoHon(long smaller, long larger)
    {
        Money a = new(smaller), b = new(larger);
        Assert.True(a < b);
        Assert.True(a <= b);
        Assert.True(b > a);
        Assert.True(b >= a);
        Assert.False(a > b);
        Assert.False(b <= a);
    }

    [Fact]
    public void ToanTuSoSanh_BangNhau()
    {
        Money a = new(4_000), b = new(4_000);
        Assert.True(a <= b);
        Assert.True(a >= b);
        Assert.False(a < b);
        Assert.False(a > b);
    }

    [Fact]
    public void SapXep_DungThuTu()
    {
        var list = new List<Money> { new(20_000), new(1_000), new(4_000) };
        list.Sort();
        Assert.Equal(new[] { new Money(1_000), new Money(4_000), new Money(20_000) }, list);
    }

    // ===================== 9. Ngữ nghĩa giá trị & kiểu (đối chiếu README Mục 4) =====================
    [Fact]
    public void LaReadonlyStruct()
    {
        Assert.True(typeof(Money).IsValueType);
        Assert.True(typeof(Money).IsDefined(typeof(IsReadOnlyAttribute), false));
    }

    [Fact]
    public void CaiDat_IEquatable_VaIComparable()
    {
        Assert.True(typeof(IEquatable<Money>).IsAssignableFrom(typeof(Money)));
        Assert.True(typeof(IComparable<Money>).IsAssignableFrom(typeof(Money)));
    }

    [Fact]
    public void KhongCoSetterCongKhai() =>
        Assert.DoesNotContain(typeof(Money).GetProperties(), p => p.SetMethod is { IsPublic: true });

    [Fact]
    public void KhongCoToanTuTru()   // phép trừ có hai nghĩa: buộc dùng CheckedSub / SubFloorZero
        => Assert.Null(typeof(Money).GetMethod("op_Subtraction"));

    [Fact]
    public void GanLaSaoChep()
    {
        var a = new Money(4_000);
        var b = a;
        a = new Money(9_000);
        Assert.Equal(4_000, b.Vnd);
    }

    [Fact]
    public void ToString_HienThiVnd() => Assert.Equal("4000đ", new Money(4_000).ToString());
}
