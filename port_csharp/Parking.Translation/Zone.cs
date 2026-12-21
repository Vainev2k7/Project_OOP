namespace Parking.Translation;

/// <summary>Mức lấp đầy của phân khu (tương đương parking::OccupancyLevel ở C++17).</summary>
public enum OccupancyLevel
{
    Normal = 0,
    NearFull = 1,
    Full = 2
}

/// <summary>
/// CAM KẾT (Entity): capacity > 0; 0 &lt;= occupied &lt;= capacity; 0 &lt; nearFullThreshold &lt; capacity.
/// Thiết lập ở constructor; mọi thuộc tính chỉ có <c>private set</c>. Mọi thao tác hoặc giữ nguyên cam kết
/// hoặc ném <see cref="DomainError"/> và KHÔNG đổi trạng thái (strong guarantee).
/// Entity: KHÔNG định nghĩa Equals/== theo giá trị; so sánh mặc định của C# là so sánh tham chiếu
/// (đúng với D3: mỗi Zone là một đối tượng có định danh riêng, khác Value Object như Money).
/// </summary>
public sealed class Zone
{
    public ZoneType Kind { get; }
    public int Capacity { get; private set; }
    public int NearFullThreshold { get; private set; }
    public int Occupied { get; private set; }

    public Zone(ZoneType kind, int capacity, int nearFullThreshold, int occupied = 0)
    {
        if (!Enum.IsDefined(kind))
        {
            throw new DomainError("Loại phân khu không hợp lệ");
        }

        RequireValid(capacity, nearFullThreshold, occupied);
        Kind = kind;
        Capacity = capacity;
        NearFullThreshold = nearFullThreshold;
        Occupied = occupied;
    }

    public int Available => Capacity - Occupied;

    /// <summary>Full: hết chỗ; NearFull: còn &lt;= ngưỡng chỗ trống; ngược lại Normal.</summary>
    public OccupancyLevel Level()
    {
        if (Available == 0) return OccupancyLevel.Full;
        if (Available <= NearFullThreshold) return OccupancyLevel.NearFull;
        return OccupancyLevel.Normal;
    }

    public void Occupy()
    {
        if (Occupied >= Capacity)
        {
            throw new DomainError($"Phân khu {ZoneName(Kind)} đã hết chỗ");
        }

        Occupied++;
    }

    public void Release()
    {
        if (Occupied <= 0)
        {
            throw new DomainError($"Phân khu {ZoneName(Kind)} không có xe để trả chỗ");
        }

        Occupied--;
    }

    public void ChangeCapacity(int newCapacity) => Reconfigure(newCapacity, NearFullThreshold);

    public void ChangeThreshold(int newThreshold) => Reconfigure(Capacity, newThreshold);

    /// <summary>Đổi đồng thời sức chứa và ngưỡng; kiểm tra cả hai trước khi gán (strong guarantee).</summary>
    public void Reconfigure(int newCapacity, int newThreshold)
    {
        if (newCapacity < Occupied)
        {
            throw new DomainError("Không thể giảm sức chứa dưới số xe đang đỗ");
        }

        RequireValid(newCapacity, newThreshold, Occupied);
        Capacity = newCapacity;
        NearFullThreshold = newThreshold;
    }

    public static string ZoneName(ZoneType kind) => kind switch
    {
        ZoneType.Bicycle => "Xe đạp",
        ZoneType.Motorbike => "Xe máy",
        ZoneType.Car => "Ô tô",
        _ => "?"
    };

    public static string LevelName(OccupancyLevel level) => level switch
    {
        OccupancyLevel.Normal => "Bình thường",
        OccupancyLevel.NearFull => "Sắp đầy",
        OccupancyLevel.Full => "Đã đầy",
        _ => "?"
    };

    private static void RequireValid(int capacity, int threshold, int occupied)
    {
        if (capacity <= 0) throw new DomainError("Sức chứa phân khu phải > 0");
        if (threshold <= 0 || threshold >= capacity)
        {
            throw new DomainError("Ngưỡng sắp đầy phải trong khoảng (0, sức chứa)");
        }

        if (occupied < 0 || occupied > capacity)
        {
            throw new DomainError("Số xe đang đỗ phải trong khoảng [0, sức chứa]");
        }
    }
}
