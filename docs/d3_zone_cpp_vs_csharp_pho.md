# D3 — Rà soát khác biệt ngữ nghĩa C++17 vs C#: `Zone` (Pho)

Đối chiếu `src/domain/entity/Zone.h/.cpp` với `port_csharp/Parking.Translation/Zone.cs`. Hai bản được kiểm bằng cùng dữ liệu đầu vào: `tests/test_pho_yc4.cpp` (4 ca Zone) và `port_csharp/Parking.Translation.Tests/ZoneTests.cs` (13 ca đạt).

| Khía cạnh | C++17 | C# (.NET 8) | Rủi ro mất cam kết và cách xử lý |
| :--- | :--- | :--- | :--- |
| **Kiểu và sao chép** | Entity xóa copy (`Zone(const Zone&) = delete`) nên không thể có hai bản cùng một phân khu | `sealed class` là kiểu tham chiếu: gán `b = a` chỉ sao chép tham chiếu, không nhân bản trạng thái | Không sao chép nhầm trạng thái. Nhưng hai biến có thể cùng trỏ một Zone, cần chú ý khi truyền đi |
| **Truy cập trạng thái** | Trường `private`, getter `const` | Thuộc tính `{ get; private set; }`, riêng `Kind` chỉ `{ get; }` | C# không có phương thức `const`: `Level()` và `Available` không bị ép chỉ đọc bởi trình biên dịch, chỉ đảm bảo bằng cách cài đặt không ghi trạng thái |
| **So sánh** | Không nạp chồng `==`; hai Zone là hai đối tượng khác nhau theo địa chỉ | `IEquatable<Zone>` + `Equals`/`GetHashCode`/`==`/`!=` **theo `Kind`** (định danh thực thể) | Nếu quên override, C# mặc định so sánh tham chiếu. Mã băm chỉ dùng `Kind` (bất biến) nên không đổi khi `Occupy`/`ChangeCapacity`, an toàn khi dùng làm khóa từ điển. Test: `Equality_IsByKindNotByState`, `Equality_StaysStableAfterStateChange` |
| **Kiểu liệt kê** | `enum class ZoneKind` — ép kiểu số bất kỳ vẫn tạo giá trị ngoài miền nhưng cần `static_cast` tường minh | `enum ZoneType` — `(ZoneType)99` hợp lệ về cú pháp | Constructor C# thêm `Enum.IsDefined(kind)` để chặn giá trị ngoài miền (test `Constructor_UndefinedKind_Throws`). Bản C++ chưa có kiểm tra tương đương vì không có đường nào tạo giá trị ngoài miền trong mã hiện tại |
| **Strong guarantee** | `reconfigure` kiểm tra rồi mới gán | Giống hệt: `RequireValid` chạy trước, chỉ gán khi hợp lệ | Test `Reconfigure_InvalidInputs_ThrowAndKeepState` kiểm trạng thái giữ nguyên sau mọi lần ném |
| **Lỗi nghiệp vụ** | `parking::DomainError` (kế thừa `std::runtime_error`) | `Parking.Translation.DomainError` (kế thừa `Exception`) | Thông báo lỗi giữ nguyên chuỗi tiếng Việt ở hai bản |
| **Vòng đời** | RAII tất định | GC; `Zone` không giữ tài nguyên ngoài bộ nhớ nên không cần `IDisposable` | Không có rủi ro rò rỉ tài nguyên ngoài bộ nhớ |
| **Tên enum** | `ZoneKind { Bicycle, Motorbike, Car }` | Dùng `ZoneType` của `ParkingTypes.cs` (cùng thứ tự 0,1,2) | Tên khác nhau nhưng giá trị số khớp; test khói của khung đã kiểm thứ tự |

**Quyết định cần nhóm xác nhận**: README ghi `Zone` "so sánh theo định danh thực thể". Bản dịch hiểu định danh là `Kind` (mỗi loại xe đúng một phân khu). Nếu nhóm muốn định danh khác (ví dụ mã phân khu riêng), cần đổi chữ ký ở cả hai bản và cập nhật D3.
