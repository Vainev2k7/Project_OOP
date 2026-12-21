# Dịch C# (.NET 8): Money và FeeSchedule — Nguyễn Văn Thiện Quý

Phần đóng góp cho bảng so sánh ngữ nghĩa C++17 ↔ C# (README Mục 4, hồ sơ D3).

## 1. Ánh xạ tệp

| C++17 (`src/domain/`) | C# (`port_csharp/Parking.Translation/`) |
|---|---|
| `common/DomainError.h` | `DomainException.cs` |
| `common/Types.h` (`VehicleType`) | `VehicleType.cs` |
| `value/Money.h/.cpp` | `Money.cs` |
| `value/FeeSchedule.h/.cpp` (`FeeScheduleSpec`) | `FeeScheduleSpec.cs`, `FeeSchedule.cs` |
| `value/DateTime.h` (`TimeOfDay`) | dùng `System.DateTime`, `System.TimeOnly` có sẵn |

## 2. Hợp đồng được giữ nguyên

| Cam kết | C++17 | C# |
|---|---|---|
| Tiền không âm | constructor ném `DomainError` | constructor ném `DomainException` |
| Không có phép trừ mơ hồ | `checkedSub` / `subFloorZero`, không có `operator-` | `CheckedSub` / `SubFloorZero`, không có `operator -` |
| Tràn số bị từ chối | kiểm tra **trước** khi tính | `checked(...)`, bắt `OverflowException` rồi ném `DomainException` |
| Biểu phí `version >= 1` | constructor kiểm tra | constructor kiểm tra |
| Nhận xe khi giờ `<= 22:00:00` | `isEntryAllowed` | `IsEntryAllowed` |
| Số đêm = số mốc `entry <= M < exit` | `countOvernights` | `CountOvernights` |
| Đổi giá = tạo biểu phí mới | không setter | không setter, `sealed class` không có `with` |

## 3. Khác biệt ngữ nghĩa và cách xử lý

| Khía cạnh | C++17 | C# | Cách xử lý trong bản dịch |
|---|---|---|---|
| Value/reference: `Money` | lớp giá trị, copy khi gán | `readonly struct`, copy khi gán | Tương đương |
| Value/reference: `FeeSchedule` | copy khi gán (lượt gửi giữ bản sao) | `sealed class`: gán là **chia sẻ tham chiếu** | An toàn vì lớp bất biến: "đổi giá" luôn tạo đối tượng mới. Test `Snapshot` chứng minh |
| Giá trị mặc định | `Money` không có constructor mặc định | struct luôn có `default(Money)`, bỏ qua constructor | `default(Money)` = 0đ, vẫn thoả cam kết. Test `Bien` kiểm tra |
| Equality | `operator==`, `operator!=` | `IEquatable<T>`, `Equals`, `GetHashCode`, `==`, `!=` | Phải viết thêm `GetHashCode` khớp với `Equals` (C++ không cần) |
| So sánh thứ tự | `operator<` | `IComparable<Money>`, `<`, `>`, `<=`, `>=` | Theo README Mục 4 |
| Tràn số | tràn số có dấu là UB, nên kiểm tra trước | `checked` ném `OverflowException` | Đổi thành `DomainException` để giữ cùng loại lỗi nghiệp vụ |
| Tạo biến thể | `FeeScheduleSpec` là struct, sửa trường rồi tạo mới | `FeeScheduleSpec` là `record`: `spec with { ... }` | `FeeSchedule` **không** là record nên không có `with` (README: "chặn with") |
| Độ chính xác thời gian | `DateTime` tự viết, tới giây | `System.DateTime` có phần lẻ giây (tick 100ns) | Làm tròn xuống tới giây trước khi so. Test `PhanLeGiayBiBoQua` |
| Giờ đóng cổng | `TimeOfDay` tự kiểm tra `[00:00:00, 23:59:59]` | `TimeOnly` có sẵn miền đó, nhưng có phần lẻ giây | Constructor từ chối giờ đóng cổng có phần lẻ giây |
| Miền năm | `[1970, 9999]` | `System.DateTime`: `[0001, 9999]` | Chưa giới hạn 1970 trong bản dịch (ngoài phạm vi Money/FeeSchedule) |
| Sở hữu và hủy | giá trị / `unique_ptr`, hủy tường minh, Rule of Zero | GC tự thu hồi | Không cần Rule of Zero hay hàm hủy |
| Kiểm soát truy cập | `private` + không setter | `private readonly` + thuộc tính chỉ có `get` | Mảng giá vé `_ticketFees` không bao giờ trả ra ngoài |
| Null | tham chiếu C++ không null | class có thể null | `<Nullable>enable</Nullable>` + `ArgumentNullException.ThrowIfNull(spec)` |

## 4. Bộ test đối chiếu (cùng dữ liệu đầu vào)

| C++ (`tests/`) | C# (`port_csharp/Parking.Translation.Tests/`) | Dữ liệu chung |
|---|---|---|
| `test_quy_money.cpp` | `MoneyTests.cs` | 4.000 + 50.000 = 54.000; `Money(-1)` bị từ chối; `MAX + 1` bị từ chối; trừ chạm sàn 0 |
| `test_quy_fee.cpp` | `FeeScheduleTests.cs` | Biểu phí mặc định README 3.2; 22:00:00 nhận / 22:00:01 chặn; vào 21:55 ra 22:00:00 → 0 đêm, 22:00:01 → 1 đêm, hôm sau 22:00:01 → 2 đêm; qua 29/02/2024 → 3 đêm; snapshot giá cũ 4.000đ |

Chạy: `dotnet test port_csharp/Parking.Translation.Tests`
