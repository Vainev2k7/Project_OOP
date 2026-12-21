# D3 — Rà soát bảng so sánh ngữ nghĩa C++17 vs C# (.NET 8) cho cả 4 thành phần (Trần Nguyên Phong)

> **Vai trò theo `README.md`**: Trần Nguyên Phong dựng khung `port_csharp/` (`Parking.Translation` & `Parking.Translation.Tests`, bật `<Nullable>enable</Nullable>`) và rà soát tổng hợp bảng so sánh ngữ nghĩa cho cả 4 thành phần dịch cốt lõi (Mục 6.2 & CLO7).
> **Trạng thái đối chiếu thực tế trên nhánh `pho/ci-test` (21/12/2026)**:
> - **Đã đối chiếu mã nguồn C++ ↔ C# chạy thật**: `Zone` (Pho — `src/domain/entity/Zone.h/.cpp` ↔ `port_csharp/Parking.Translation/Zone.cs`, `ZoneTests.cs`: **12/12 đạt**; `SmokeTests.cs`: **3/3 đạt**; tổng **15/15 ca xUnit đạt**).
> - **Đã rà trên mã nguồn C++ thật & chốt danh sách bẫy ngữ nghĩa cho bản dịch C#**: `Money` & `FeeSchedule` (Quý — chờ Quý đẩy `Money.cs`, `FeeSchedule.cs`), `IPricingPolicy` + `TicketPricingPolicy` + `PricingContext` (Huy — chờ Huy đẩy `PricingPolicy.cs`).

---

## 1. Bảng so sánh ngữ nghĩa tổng hợp theo 5 trục (C++17 vs C# .NET 8)

| Trục ngữ nghĩa | C++17 (`src/domain/`) | C# (.NET 8) (`port_csharp/`) | Rủi ro mất cam kết khi dịch & Quy tắc bắt buộc kiểm chứng |
| :--- | :--- | :--- | :--- |
| **1. Ngữ nghĩa Giá trị vs Tham chiếu** | Value Object (`Money`, `FeeSchedule`) là giá trị trên stack, copy tự do theo Rule of Zero; Entity (`Zone`) xóa copy (`= delete`) để giữ định danh duy nhất. | `readonly struct` cho `Money` (value type); `sealed class` bất biến cho `FeeSchedule` (reference type nhưng chặn sửa/chặn `with`); `sealed class` có trạng thái cho `Zone` (reference type). | Nếu dùng `record` cho `FeeSchedule`, cú pháp `with { Version = 0 }` bỏ qua constructor kiểm tra bất biến → **cấm `record`, dùng `sealed class`**. Với `readonly struct Money`, `default(Money)` tạo `Vnd = 0` vẫn thỏa bất biến `>= 0`. |
| **2. Equality (So sánh bằng)** | Value Object (`Money`, `FeeSchedule`) nạp chồng `operator==`/`!=` so sánh theo từng trường; Entity (`Zone`) không định nghĩa `==` theo giá trị. | `Money` & `FeeSchedule` bắt buộc triển khai `IEquatable<T>`, override `Equals(object?)`, `GetHashCode()`, `==`, `!=` theo giá trị; `Zone` **không** override `Equals` (giữ so sánh tham chiếu mặc định). | Quên override `Equals`/`GetHashCode` khiến `FeeSchedule` bị so sánh tham chiếu (2 bản biểu phí giống hệt nhau lại báo khác nhau); với mảng phí bên trong `FeeSchedule`, `Array.Equals` trong C# so sánh tham chiếu nên phải so sánh từng phần tử (`SequenceEqual` hoặc 3 trường rõ ràng). |
| **3. Tràn số & Kiểm tra bất biến** | `Money::operator+` và `Money::times` kiểm tra trước với `kMax - other` / `kMax / factor` để tránh Undefined Behavior và ném `DomainError`; `FeeSchedule` kiểm tra `version >= 1`, `exit >= entry`. | `Money` dùng khối `checked { ... }` và bắt `OverflowException` để ném `DomainError`; `Zone` thêm `Enum.IsDefined(kind)` chặn `(ZoneType)99` (vì C# cho ép số bất kỳ sang enum mà không lỗi cú pháp). | Nếu quên `checked` trong C#, cộng/nhân tràn `long` sẽ **wrap-around âm thầm thành số âm** phá vỡ bất biến `Vnd >= 0`! |
| **4. Sở hữu, Vòng đời & Tài nguyên** | RAII tất định (destructor chạy ngay khi ra khỏi scope), `std::unique_ptr`, tham chiếu `const&` không null (như `const FeeSchedule& fee` trong `PricingContext`). | Garbage Collector (GC) tự thu hồi bộ nhớ; không có destructor tất định (tài nguyên ngoài bộ nhớ phải dùng `IDisposable`/`using`); kiểu tham chiếu có thể nhận `null`. | 4 lớp dịch đều thuần bộ nhớ nên không cần `IDisposable`. Phải bật `<Nullable>enable</Nullable>` và kiểm tra `ArgumentNullException` / `DomainError` cho `PricingContext` & `FeeSchedule` vì C# không đảm bảo tham chiếu khác `null` tại runtime như `const&` C++. |
| **5. Đa hình & Kiểm soát truy cập** | Interface thuần có `virtual ~IX() = default`, lớp cài đặt dùng `final` & `override`; hàm chỉ đọc được trình biên dịch ép bằng từ khóa `const`; lỗi nghiệp vụ là `parking::DomainError`. | `interface IPricingPolicy` (không cần virtual destructor), lớp cài đặt dùng `sealed class`; thuộc tính dùng `{ get; }` hoặc `{ get; private set; }`; lỗi nghiệp vụ là `Parking.Translation.DomainError`. | C# **không có `const` method** như C++ (`Zone.Level()`, `FeeSchedule.CountOvernights(...)` không được trình biên dịch cấm sửa trạng thái) → phải giữ kỷ luật chỉ đọc và kiểm chứng bằng test trạng thái không đổi sau khi gọi. |

---

## 2. Checklist rà soát chi tiết cho từng thành phần (4/4)

### 2.1. `Zone` — Trần Hoàng Pho (**Đã rà trên mã nguồn thật ✅**)
- **Đối chiếu tệp**: `src/domain/entity/Zone.h/.cpp` ↔ `port_csharp/Parking.Translation/Zone.cs` + `ZoneTests.cs` (chi tiết từng dòng xem thêm `docs/d3_zone_cpp_vs_csharp_pho.md`).
- **Kết quả rà soát**:
  - Giữ đúng 100% cam kết `capacity > 0`, `0 <= occupied <= capacity`, `0 < nearFullThreshold < capacity` qua `RequireValid(...)` trước khi gán (Strong Guarantee).
  - Đúng ngữ nghĩa Entity: `sealed class`, thuộc tính `private set` (`Kind` chỉ `get`), giữ nguyên so sánh tham chiếu mặc định (kiểm chứng bởi test `Equality_IsByReferenceNotByValue`).
  - Khắc phục tốt khác biệt enum C#: chặn `(ZoneType)99` bằng `Enum.IsDefined(kind)` (`Constructor_UndefinedKind_Throws`).
  - Khớp thứ tự enum `ZoneKind` (C++) ↔ `ZoneType` (C# `ParkingTypes.cs`: `0, 1, 2`).
  - `dotnet test`: **12/12 ca `ZoneTests` đạt** (cùng dữ liệu đầu vào với `test_pho_yc4.cpp`).

### 2.2. `Money` — Nguyễn Văn Thiện Quý (**Đã rà bản C++ thật, chờ bản C#**)
- **Đối chiếu C++ hiện tại (`src/domain/value/Money.h/.cpp`)**: có `explicit Money(int64_t vnd = 0)`, `vnd()`, `operator+`, `times(int)`, `checkedSub`, `subFloorZero` (`noexcept`), đủ 6 phép so sánh `==, !=, <, <=, >, >=`.
- **Điểm Phong sẽ kiểm tra khi Quý đẩy `Money.cs` & `MoneyTests.cs`**:
  1. Khai báo `public readonly struct Money : IEquatable<Money>, IComparable<Money>`.
  2. Constructor ném `DomainError` khi `vnd < 0`; `default(Money)` hợp lệ với `Vnd == 0`.
  3. Cả phép cộng (`+`) lẫn `Times(int)` bọc `checked { ... }` và chuyển `OverflowException` → `DomainError` (cùng hành vi với `kMax - other` và `kMax / factor` ở C++).
  4. `CheckedSub` ném `DomainError` khi `this < other`; `SubFloorZero` trả `new Money(0)` không ném ngoại lệ.
  5. Override `Equals(object?)`, `GetHashCode()`, `==`, `!=`, `<`, `<=`, `>`, `>=` khớp `test_quy_money.cpp`.

### 2.3. `FeeSchedule` — Nguyễn Văn Thiện Quý (**Đã rà bản C++ thật, chờ bản C#**)
- **Đối chiếu C++ hiện tại (`src/domain/value/FeeSchedule.h/.cpp`)**: nhận `FeeScheduleSpec` (mặc định `version = 1`, xe đạp `1.000`, xe máy `4.000`, ô tô `20.000`, thẻ tháng `50.000`, qua đêm `50.000`, mất thẻ `50.000`, cấp lại `20.000`, đóng cổng `22:00:00`), giữ `std::array<Money, 3>`, kiểm tra `version >= 1`, cung cấp `isEntryAllowed`, `countOvernights(entry, exit)` (đếm mốc `entry <= M < exit`, ném `DomainError` nếu `exit < entry`), và `operator==`/`!=` theo giá trị.
- **Điểm Phong sẽ kiểm tra khi Quý đẩy `FeeSchedule.cs` & `FeeScheduleTests.cs`**:
  1. Khai báo `public sealed class FeeSchedule : IEquatable<FeeSchedule>` — **không dùng `record`** để chặn `with` phá bất biến `Version >= 1`.
  2. Không để lộ mảng `Money[]` nội bộ ra ngoài (chỉ truy xuất qua `TicketFeeFor(VehicleType)`).
  3. `Equals` / `GetHashCode` / `==` / `!=` so sánh theo **giá trị** tất cả các trường (kể cả giá của cả 3 loại xe).
  4. `CountOvernights` kiểm chứng đúng ca biên `21:55 → 22:00:00` (`0` đêm) và `21:55 → 22:00:01` (`1` đêm), khớp `test_quy_fee.cpp`.

### 2.4. `IPricingPolicy` + `TicketPricingPolicy` (+ `PricingContext`) — Trần Gia Huy (**Đã rà bản C++ thật, chờ bản C#**)
- **Đối chiếu C++ hiện tại (`src/domain/pricing/IPricingPolicy.h`, `TicketPricingPolicy.h/.cpp`)**:
  - `PricingContext` chứa `vehicleType`, `entryTime`, `exitTime`, `const FeeSchedule& fee`.
  - `IPricingPolicy` có `key()` và `baseFee(const PricingContext&) const`.
  - `TicketPricingPolicy` (`final`) trả `key() == "ticket"` và `baseFee(ctx) == ctx.fee.ticketFeeFor(ctx.vehicleType)`.
- **Điểm Phong sẽ kiểm tra khi Huy đẩy `PricingPolicy.cs` & `TicketPricingPolicyTests.cs`**:
  1. `PricingContext` kiểm tra `Fee` không `null` (khắc phục khác biệt giữa `const FeeSchedule&` C++ và reference type C#) và chặn `Enum.IsDefined(vehicleType)`.
  2. `IPricingPolicy` là `interface` thuần; `TicketPricingPolicy` là `sealed class` cài `IPricingPolicy`, không có `switch`/`if` theo `CardKind`.
  3. Đối chiếu cùng dữ liệu đầu vào cho cả 3 loại xe (xe đạp `1.000đ`, xe máy `4.000đ`, ô tô `20.000đ`) và biểu phí cập nhật phiên bản mới.
