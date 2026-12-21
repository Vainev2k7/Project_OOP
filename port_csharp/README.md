# Parking.Translation — Phần dịch có giới hạn sang C# (.NET 8)

Khung project do **Trần Nguyên Phong** dựng sẵn (bật `<Nullable>enable</Nullable>`, xUnit test runner) cho nhóm 12 hoàn thành phần dịch 4 thành phần cốt lõi theo `README.md` Mục 4 và yêu cầu đồ án OOPR230279 (Mục 6.2).

## 1. Cấu trúc và phân công thêm mã nguồn

```text
port_csharp/
├─ Parking.Translation.sln
├─ Parking.Translation/
│  ├─ DomainError.cs              # [Phong] Ngoại lệ nghiệp vụ chung
│  ├─ ParkingTypes.cs             # [Phong] Enum chung (VehicleType, ZoneType, CardKind, ExitReason)
│  ├─ Money.cs                    # [Quý]   readonly struct, IEquatable<Money>, IComparable<Money>, checked (+)
│  ├─ FeeSchedule.cs              # [Quý]   sealed class, IEquatable<FeeSchedule>, bất biến (chặn with)
│  ├─ Zone.cs                     # [Pho]   sealed class, private set, so sánh theo định danh thực thể
│  └─ PricingPolicy.cs            # [Huy]   IPricingPolicy, PricingContext, TicketPricingPolicy
└─ Parking.Translation.Tests/
   ├─ SmokeTests.cs               # [Phong] Test khói khung project
   ├─ MoneyTests.cs               # [Quý]   Test đối chiếu cùng dữ liệu đầu vào với C++
   ├─ FeeScheduleTests.cs         # [Quý]
   ├─ ZoneTests.cs                # [Pho]
   └─ TicketPricingPolicyTests.cs # [Huy]
```

## 2. Lệnh biên dịch & chạy kiểm thử

```bash
dotnet test port_csharp/Parking.Translation.Tests
```

## 3. Khung bảng rà soát khác biệt ngữ nghĩa C++17 vs C# (đối chiếu D3)

| Khía cạnh ngữ nghĩa | C++17 (`src/domain/`) | C# (.NET 8) (`port_csharp/`) | Rủi ro mất cam kết cần kiểm chứng |
| :--- | :--- | :--- | :--- |
| **Value vs Reference** | Value Object (`Money`, `FeeSchedule`) là giá trị trên stack; Entity xóa copy (`= delete`) | `readonly struct` cho `Money`; `sealed class` cho `FeeSchedule` và `Zone` | Tránh dùng `record` tự sinh `with` làm lọt trạng thái sai của `FeeSchedule`; `struct` cần tránh để mặc định phá cam kết nếu có bất biến khác `0` |
| **Equality (So sánh bằng)** | Nạp chồng `operator==` / `operator!=` theo giá trị cho Value Object; so sánh định danh cho Entity | Triển khai `IEquatable<T>`, override `Equals`/`GetHashCode`, `==`/`!=` cho `Money` & `FeeSchedule`; `Zone` so sánh theo định danh | Quên override `Equals`/`GetHashCode` khiến `FeeSchedule` bị so sánh tham chiếu mặc định của `object` |
| **Tràn số nguyên** | Kiểm tra thủ công `std::numeric_limits<long long>::max()` trước khi cộng | Dùng khối `checked { ... }` chuyển `OverflowException` sang `DomainError` | Không dùng `checked` sẽ bị wrap-around âm thầm trong C# |
| **Sở hữu & Vòng đời** | Xác định tất định qua RAII, `std::unique_ptr`, destructor; không dùng `shared_ptr` | Garbage Collector (GC) quản lý bộ nhớ; tài nguyên ngoài bộ nhớ dùng `IDisposable`/`using` | Không dựa vào finalizer để giải phóng tài nguyên đúng lúc |
| **Đa hình & Kiểm soát truy cập** | `virtual ... = 0`, `virtual ~Base() = default`, `override`, `final`, `const` method | `interface IPricingPolicy`, `sealed class TicketPricingPolicy`, `private set` | C# không có `const` method như C++; giữ bất biến qua `readonly` / `private set` và bật `<Nullable>enable</Nullable>` |
