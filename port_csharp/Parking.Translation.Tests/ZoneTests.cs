using Parking.Translation;
using Xunit;

namespace Parking.Translation.Tests;

/// <summary>
/// Đối chiếu bản dịch C# của Zone với test C++ (tests/test_pho_yc4.cpp) cùng dữ liệu đầu vào:
/// zone_constructor_vi_pham_cam_ket, zone_occupy_release_bien, zone_level, zone_doi_suc_chua_va_nguong.
/// </summary>
public sealed class ZoneTests
{
    // ---- Constructor vi phạm cam kết (nhóm "vi phạm") và biên hợp lệ ----
    [Theory]
    [InlineData(0, 1, 0)]    // sức chứa 0
    [InlineData(10, 0, 0)]   // ngưỡng 0
    [InlineData(10, 10, 0)]  // ngưỡng = sức chứa
    [InlineData(10, 3, 11)]  // đang đỗ > sức chứa
    [InlineData(10, 3, -1)]  // đang đỗ âm
    public void Constructor_ViolatingCommitment_Throws(int capacity, int threshold, int occupied)
    {
        Assert.Throws<DomainError>(() => new Zone(ZoneType.Motorbike, capacity, threshold, occupied));
    }

    [Fact]
    public void Constructor_UndefinedKind_Throws()
    {
        Assert.Throws<DomainError>(() => new Zone((ZoneType)99, 10, 3));
    }

    [Fact]
    public void Constructor_ValidBoundary_FullIsAllowed()
    {
        var z = new Zone(ZoneType.Motorbike, 10, 3, 10);
        Assert.Equal(OccupancyLevel.Full, z.Level());
        Assert.Equal(0, z.Available);
    }

    // ---- Occupy / Release ở biên, strong guarantee ----
    [Fact]
    public void OccupyRelease_Boundaries_KeepStateWhenThrowing()
    {
        var z = new Zone(ZoneType.Car, 2, 1);
        Assert.Throws<DomainError>(() => z.Release());  // rỗng
        z.Occupy();
        z.Occupy();
        Assert.Equal(2, z.Occupied);
        Assert.Equal(0, z.Available);
        Assert.Throws<DomainError>(() => z.Occupy());   // đầy
        Assert.Equal(2, z.Occupied);                    // không đổi sau khi ném
        z.Release();
        Assert.Equal(1, z.Occupied);
    }

    // ---- Mức lấp đầy ----
    [Fact]
    public void Level_TransitionsNormalNearFullFull()
    {
        var z = new Zone(ZoneType.Motorbike, 10, 3);
        Assert.Equal(OccupancyLevel.Normal, z.Level());
        for (var i = 0; i < 6; i++) z.Occupy();         // còn 4 chỗ
        Assert.Equal(OccupancyLevel.Normal, z.Level());
        z.Occupy();                                     // còn 3 chỗ
        Assert.Equal(OccupancyLevel.NearFull, z.Level());
        for (var i = 0; i < 3; i++) z.Occupy();         // còn 0
        Assert.Equal(OccupancyLevel.Full, z.Level());
    }

    // ---- Đổi sức chứa / ngưỡng ----
    [Fact]
    public void Reconfigure_InvalidInputs_ThrowAndKeepState()
    {
        var z = new Zone(ZoneType.Motorbike, 10, 3, 5);
        Assert.Throws<DomainError>(() => z.ChangeCapacity(4));    // < occupied
        Assert.Throws<DomainError>(() => z.ChangeCapacity(3));    // <= ngưỡng và < occupied
        Assert.Throws<DomainError>(() => z.ChangeThreshold(10));  // >= sức chứa
        Assert.Throws<DomainError>(() => z.ChangeThreshold(0));
        Assert.Throws<DomainError>(() => z.Reconfigure(5, 5));    // ngưỡng >= sức chứa
        Assert.Equal(10, z.Capacity);                             // không đổi sau mọi lần ném
        Assert.Equal(3, z.NearFullThreshold);

        z.ChangeCapacity(5);                                      // đúng bằng occupied: hợp lệ
        Assert.Equal(5, z.Capacity);
        z.Reconfigure(8, 2);
        Assert.Equal(8, z.Capacity);
        Assert.Equal(2, z.NearFullThreshold);
    }

    // ---- Khác biệt ngữ nghĩa C++ vs C#: so sánh theo định danh thực thể ----
    [Fact]
    public void Equality_IsByKindNotByState()
    {
        var a = new Zone(ZoneType.Car, 10, 3);
        var b = new Zone(ZoneType.Car, 50, 5, 20);   // cùng loại, trạng thái khác
        var c = new Zone(ZoneType.Motorbike, 10, 3); // khác loại, trạng thái giống a

        Assert.Equal(a, b);
        Assert.True(a == b);
        Assert.Equal(a.GetHashCode(), b.GetHashCode());
        Assert.NotEqual(a, c);
        Assert.True(a != c);
        Assert.False(a.Equals(null));
    }

    [Fact]
    public void Equality_StaysStableAfterStateChange()
    {
        var a = new Zone(ZoneType.Car, 10, 3);
        var hash = a.GetHashCode();
        a.Occupy();
        a.ChangeCapacity(20);
        Assert.Equal(hash, a.GetHashCode());  // mã băm chỉ phụ thuộc Kind (bất biến)
    }

    [Fact]
    public void Names_MatchCppStrings()
    {
        Assert.Equal("Xe máy", Zone.ZoneName(ZoneType.Motorbike));
        Assert.Equal("Sắp đầy", Zone.LevelName(OccupancyLevel.NearFull));
    }
}
