# Báo cáo Kiểm thử & Bằng chứng An toàn (D5) — Nguyễn Văn Thiện Quý

> **Thành viên**: Nguyễn Văn Thiện Quý (YC2 lệnh tạm giữ, MC1 value object nền + đồng hồ + luồng cổng, dịch C# `Money`/`FeeSchedule`)
> **Bản đối chiếu**: nhánh tích hợp 4 thành viên `pho/ci-test` (commit `d603348`).
> **Máy chạy**: > **Máy chạy**: Windows 11, g++ 15.2.0 (MSYS2 ucrt64), .NET SDK 8.0.428; chạy ngày 22/12/2026.
> **Tệp bằng chứng kèm theo**:
> - Log chạy toàn bộ bộ test & Sanitizer của nhóm: `docs/d5_test_sanitizer_log.txt` (Phong tổng hợp)
> - Nhật ký debug cá nhân: `docs/debug_quy.md`
> - Test C++ của Quý: `tests/test_quy_money.cpp`, `test_quy_datetime.cpp`, `test_quy_plate.cpp`, `test_quy_fee.cpp`, `test_quy_hold.cpp`, `test_quy_hold_registry.cpp`, `test_quy_clock.cpp`, `test_quy_exit_quote.cpp`
> - Test C#: `port_csharp/Parking.Translation.Tests/MoneyTests.cs`, `FeeScheduleTests.cs`, `MoneyEdgeTests.cs`, `FeeScheduleEdgeTests.cs` (nhánh `quy/ci-csharp`)

---

## 1. Tóm tắt kết quả kiểm chứng thật (Mục 5.3)

| Hạng mục kiểm chứng | Lệnh thực thi | Kết quả |
| :--- | :--- | :--- |
| **Tách tầng (Mục 7)** | `grep -rnE "#include <(iostream\|fstream\|sstream\|cstdio\|ctime\|chrono\|filesystem\|random)>" src/domain` | **ĐẠT**: 0 include bị cấm trong `src/domain/`. `<ctime>` chỉ xuất hiện ở `src/infrastructure/SystemClock.cpp`. |
| **Biên dịch sạch C++17** | `cmake -S . -B build && cmake --build build` (`-std=c++17 -Wall -Wextra -Wpedantic`) | **ĐẠT**: 0 cảnh báo. |
| **Bộ test tự động C++** | `./build/parking_tests` | **ĐẠT**: **654 checks, 0 failures** (cả nhóm); 8 tệp `test_quy_*.cpp` của Quý gồm **204 lệnh `CHECK*`**. |
| **AddressSanitizer + UBSan** | `cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug && cmake --build build-debug && ./build-debug/parking_tests` | **ĐẠT**: **654 checks, 0 failures**, 0 rò rỉ, 0 use-after-free, 0 UB. |
| **Phần dịch C# (.NET 8)** | `dotnet test port_csharp/Parking.Translation.Tests` | **ĐẠT**: **130 passed, 0 failed** trên nhánh `quy/ci-csharp`. Trong đó **115 ca của Quý**: 15 ca đối chiếu cùng dữ liệu với `test_quy_money.cpp`/`test_quy_fee.cpp` + 100 ca biên/ngoại lệ; 15 ca còn lại là của nhóm. |
| **CI GitHub Actions** | Workflow `sanitizer.yml` (job `cpp` + job `csharp`) trên nhánh `quy/ci-csharp` || **ĐẠT**: job `cpp` (ASan/UBSan, 654 checks, 0 failures) ✅, job `csharp` (130 passed) ✅ — https://github.com/Vainev2k7/Project_OOP/actions/runs/50960120259 ||
| **Kiểm thử đột biến (mutation) thủ công** | Sửa một dòng, chạy lại test, trả code về bằng `git restore` | **ĐẠT**: C++ 5/5 và C# 5/5 lỗi cố ý bị bắt (xem mục 4). |

---

## 2. Phạm vi test của Quý

| Tệp | Số lệnh `CHECK*` | Nội dung |
| :--- | ---: | :--- |
| `test_quy_money.cpp` | 16 | `Money` |
| `test_quy_datetime.cpp` | 50 | `TimeOfDay`, `DateTime`, năm nhuận, `addDays` |
| `test_quy_plate.cpp` | 23 | `trimCopy`, `LicensePlate` |
| `test_quy_fee.cpp` | 32 | `FeeSchedule`, mốc đóng cổng, đếm đêm |
| `test_quy_exit_quote.cpp` | 16 | `ExitQuote` |
| `test_quy_hold.cpp` | 29 | `SecurityHold` (+ 2 `static_assert`) |
| `test_quy_hold_registry.cpp` | 33 | `HoldRegistry` |
| `test_quy_clock.cpp` | 5 | `IClock`, `FakeClock` |
| **Cộng** | **204** | |
| C# (4 tệp) | 115 ca | `Money`, `FeeSchedule`, `FeeScheduleSpec` |

---

## 3. Ma trận ánh xạ Cam kết (P1) → Ca kiểm thử

| Class | Cam kết cốt lõi (P1) | Ca hợp lệ | Ca biên | Ca cố tình vi phạm | Tệp test |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **`Money`** | `vnd >= 0`; không tràn ngầm; không có phép trừ mơ hồ | `4.000 + 50.000 = 54.000`; `times(3)`; `checkedSub` | Trừ bằng nhau ra 0; `subFloorZero` chạm sàn 0; `MAX-1 + 1 == MAX` | `Money(-1)`; `checkedSub` ra âm; `times(-1)`; `MAX + 1`; `(MAX/2+1).times(2)` | `test_quy_money.cpp` |
| **`TimeOfDay` / `DateTime`** | Miền giá trị hợp lệ; năm nhuận; bất biến; so sánh tới từng giây | Tạo ngày giờ thường; `addDays(30)` | `1970-01-01 00:00:00` và `9999-12-31 23:59:59`; 29/02 năm 2000 & 2024; `addDays` qua giao thừa, lùi về 29/02; `22:00:00 < 22:00:01` | Năm 1969/10000; tháng 0/13; 31/04; 29/02 năm 2100 & 2026; giờ 24; `addDays` vượt 9999 hoặc trước 1970; `addDays(INT_MAX)` | `test_quy_datetime.cpp` |
| **`LicensePlate`** | Chuẩn hóa; độ dài `[5,15]`; tập ký tự | `" 59x1-123.45 "` → `59X1-123.45`; dùng làm khóa `std::map` | Độ dài 5 và 15; `"   ABCD   "` (chỉ 4 sau trim) | Độ dài 4/16; rỗng; toàn khoảng trắng; dấu cách giữa; `@`, `/`, `_`; chữ có dấu `Đ` | `test_quy_plate.cpp` |
| **`FeeSchedule`** | `version >= 1`; nhận xe khi `<= 22:00:00`; đêm = mốc `entry <= M < exit`; bản sao không đổi khi đổi giá | Đọc đủ biểu phí mặc định README 3.2 | 22:00:00 nhận / 22:00:01 chặn; vào 21:55 ra 22:00:00 → 0 đêm, 22:00:01 → 1, hôm sau 22:00:01 → 2; vào đúng 22:00:00; qua 29/02 → 3 đêm | `version = 0`; giờ ra trước giờ vào; khoản âm (chặn ở `Money`); giờ đóng cổng 24:00:00 (chặn ở `TimeOfDay`) | `test_quy_fee.cpp` |
| **`ExitQuote`** | Các khoản nhất quán; `total()` tính ra; `sameChargesAs` bỏ qua thời điểm | Báo giá thường, qua đêm, mất thẻ | Thẻ tháng 0đ; phạt 0đ khi mất thẻ | `sessionId = 0`; đêm âm; 0 đêm mà có phí đêm; ra thường mà bị phạt; tổng tràn số | `test_quy_exit_quote.cpp` |
| **`SecurityHold`** | Một chiều Active → Lifted; strong guarantee; cấm copy | Lập và gỡ lệnh; lý do được trim | Gỡ đúng thời điểm lập | `holdId/sessionId = 0`; lý do/người lập rỗng; gỡ trước thời điểm lập, thiếu người gỡ/ghi chú (lệnh **vẫn Active**); gỡ lần 2; `static_assert` không copy được | `test_quy_hold.cpp` |
| **`HoldRegistry`** | Tối đa một Active mỗi lượt; số hiệu tăng dần, không tiêu hao khi lỗi; giữ lịch sử | Cấp số 1, 2, …; gỡ; lập lại H-2 sau khi gỡ H-1 | Con trỏ quan sát không treo sau 100 lần lập (chạy dưới ASan) | Lập trùng (sổ không đổi kích thước); lý do rỗng (số hiệu **không** bị tiêu hao); gỡ lượt không có lệnh; `restoreHold` trùng mã / trùng Active / `nullptr` | `test_quy_hold_registry.cpp` |
| **`IClock` / `FakeClock`** | Domain đọc giờ qua interface; test tất định | Đọc giờ qua `const IClock&` (đa hình) | Đặt `22:00:00` / `22:00:01` | — | `test_quy_clock.cpp` |
| **Luồng cổng trong `ParkingLot`** | Nhận xe tới đúng 22:00:00; báo giá đổi khi qua mốc; xác nhận bị từ chối khi lượt đã đóng hoặc có lệnh tạm giữ lập giữa hai bước; lỗi ghi sự kiện không đổi sổ | Vào → báo giá → xác nhận | Vào lúc 22:00:00 được, 22:00:01 bị chặn; báo giá 4.000đ lúc 22:00:00 thành 54.000đ lúc 22:00:01 | Xác nhận lần 2 (lượt đã đóng); lập lệnh tạm giữ giữa báo giá và xác nhận; `IoError` khi ghi sự kiện | `test_flow.cpp` (dòng 48–63, 127–128, 168–204) |

**Chỗ còn thiếu, sẽ bổ sung**: chưa có ca test riêng cho "lập lệnh tạm giữ cho lượt **đã đóng**" ở mức `ParkingLot`. Ca này đang được bảo vệ bởi dòng `if (!sessions_.isOpen(sessionId)) throw ...` trong `ParkingLot::placeHold`.

---

## 4. Chứng minh sử dụng Fake viết tay (Mục 7.3)

| Lớp Fake | Interface thay thế | Mục đích | Tệp test dùng thật |
| :--- | :--- | :--- | :--- |
| **`FakeClock`** | `IClock` | Cố định ngày `2026-12-16`; đặt đúng `22:00:00` / `22:00:01` để kiểm tra mốc đóng cổng và báo giá qua đêm; không phụ thuộc giờ máy | `test_quy_clock.cpp`, `test_flow.cpp`, `test_smoke.cpp` |

`SystemClock` (đồng hồ thật) **không** có test tự động: đúng quy định "không dùng đồng hồ thật trong test" (README Mục 2). Nó chỉ được tạo trong `main.cpp`.

---

## 5. Kiểm thử đột biến thủ công (bằng chứng bộ test bắt được lỗi thật)

Cách làm: sửa đúng một dòng code, build lại, chạy `parking_tests` (hoặc `dotnet test`), ghi ca nào trượt, rồi trả code về bằng `git restore <tệp>`.

**C++** (chạy trên `pho/ci-test`, bộ test gốc: 654 checks, 0 failures)

| # | Lỗi cố ý đưa vào | Kết quả | Ca test bắt được |
| :--- | :--- | :--- | :--- |
| 1 | `Money.cpp`: `if (vnd < 0)` → `if (vnd <= 0)` | Test trượt rồi dừng hẳn vì ngoại lệ không bắt được | `test_quy_money.cpp:15` `CHECK_NOTHROW(Money{0})`; các test lưu/nạp của Pho cũng trượt |
| 2 | `FeeSchedule.h`: `isEntryAllowed` `<=` → `<` | 3 failures | `test_quy_fee.cpp:29` (22:00:00 phải được nhận), `test_flow.cpp:49, 52` |
| 3 | `FeeSchedule.cpp`: `mark < exit` → `mark <= exit` | 3 failures | `test_quy_fee.cpp:35` (ra đúng 22:00:00 là 0 đêm), `test_flow.cpp:60, 61` |
| 4 | `HoldRegistry.cpp`: tăng `nextHoldId_` trước khi tạo `SecurityHold` | 1 failure | `test_quy_hold_registry.cpp:56` (lý do rỗng không tiêu hao số hiệu) |
| 5 | `SecurityHold.h`: xóa hai dòng `= delete` | **Không biên dịch được** | 2 `static_assert` ở `test_quy_hold.cpp:14, 15` |

Quý đã tự chạy lại cả 5 ca C++ trên Windows (g++ MSYS2, `build.ps1`) ngày 22/12/2026; kết quả khớp bảng trên. Ở ca #1, chương trình dừng ngay sau các dòng `[FAIL]` của `test_pho_lot.cpp:127–136`, không in dòng tổng kết.

**C#** (bộ test gốc: 115/115 đạt)

| # | Lỗi cố ý đưa vào | Số ca trượt |
| :--- | :--- | ---: |
| 1 | `Money`: `vnd < 0` → `vnd < -1` | 1 |
| 2 | `Money`: để `OverflowException` lọt ra thay vì đổi thành `DomainError` | 2 |
| 3 | `FeeSchedule.IsEntryAllowed`: `<=` → `<` | 4 |
| 4 | `FeeSchedule.CountOvernights`: `entry <= mark` → `entry < mark` | 1 |
| 5 | `FeeSchedule.Equals`: bỏ so sánh `MonthlyFee` | 1 |

**Nhận xét**: ở lỗi #1, harness của nhóm không bắt ngoại lệ ném ra bên trong `CHECK_EQ`, nên chương trình test dừng giữa chừng chứ không in tổng kết. Lỗi vẫn bị phát hiện (mã thoát khác 0), nhưng các ca phía sau không được chạy.

---

## 6. Sở hữu & vòng đời phần của Quý (MC2 liên quan)

```mermaid
flowchart TD
    Lot["ParkingLot"] -->|"sở hữu giá trị (holds_)"| HR["HoldRegistry"]
    HR -->|"unique_ptr (sở hữu độc quyền)"| SH1["SecurityHold H-1 (Lifted)"]
    HR -->|"unique_ptr"| SH2["SecurityHold H-2 (Active)"]
    UI["ConsoleUI / test"] -. "quan sát const SecurityHold*" .-> SH2
    SH1 -. "khóa SessionId" .-> S["ParkingSession (SessionRegistry của Huy)"]
    SH2 -. "khóa SessionId" .-> S
    Sess["ParkingSession"] -->|"bản sao giá trị feeSnapshot_"| FS["FeeSchedule"]
```

- **Ai tạo**: `HoldRegistry::placeHold` (`std::make_unique`) hoặc `restoreHold` khi nạp snapshot.
- **Ai sở hữu**: `HoldRegistry` (độc quyền). **Ai quan sát**: `ParkingLot::activeHolds()`, `ConsoleUI` qua `const SecurityHold*`.
- **Khi nào hủy**: khi `HoldRegistry` bị hủy (cùng `ParkingLot`). Gỡ lệnh **không** hủy đối tượng, chỉ chuyển sang Lifted.
- **Bằng chứng**: `static_assert` không copy được; test con trỏ quan sát sau 100 lần lập chạy sạch dưới ASan; bộ test nhóm sạch ASan/UBSan. Nhật ký vòng đời (`[CREATE]`/`[DESTROY]`) của nhóm nằm ở kịch bản `MP-0001` (Pho) và `AtomicFileWriter` (Phong).

---

## 7. Cách tự chạy lại

```powershell
# Toàn bộ bộ test của nhóm (không cần CMake)
powershell -ExecutionPolicy Bypass -File .\build.ps1

# Sanitizer (Linux/WSL)
cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug && cmake --build build-debug && ./build-debug/parking_tests

# Phần dịch C# (đứng ở nhánh quy/ci-csharp)
dotnet test port_csharp/Parking.Translation.Tests
```

## 8. Giới hạn

- `SystemClock` không có test tự động (cố ý, xem mục 4).
- Chưa có ca test riêng cho "lập lệnh tạm giữ cho lượt đã đóng" ở mức `ParkingLot` (xem mục 3).
- Sanitizer chỉ chạy được trên Linux/WSL hoặc CI; trên Windows chỉ chạy bản thường.
