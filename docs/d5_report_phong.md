# Báo cáo Kiểm thử & Bằng chứng An toàn (D5) — Trần Nguyên Phong

> **Thành viên**: Trần Nguyên Phong (YC3, MC2 lưu trữ/RAII/build & `main.cpp`, khung C# `port_csharp/`)
> **Cập nhật theo bản tích hợp 4 thành viên (`pho/ci-test`, ngày 21/12/2026)**:
> - Bản riêng Phong trước khi ghép nhóm: `164 checks, 0 failures`, `3/3` xUnit C#.
> - Bản tích hợp đủ 4 thành viên (`pho/ci-test` trước refactor D6): **`654 checks, 0 failures`**, **`15/15`** xUnit C# (`SmokeTests` 3 + `ZoneTests` 12).
> - Bản sau refactor D6 & bổ sung ca biên tràn số tổng doanh thu ca (`yc3_tong_doanh_thu_ca_tran_so`): **`656 checks, 0 failures`**, **`15/15`** xUnit C#.
> **Tệp bằng chứng gốc kèm theo**:
> - Log biên dịch, chạy toàn bộ bộ test & Sanitizer thật: `docs/d5_test_sanitizer_log.txt`
> - Log vòng đời MC2 thật (chạy dưới ASan/UBSan): `docs/d5_lifetime_log_mc2_phong.txt`
> - Nhật ký debug cá nhân: `docs/debug_phong.md`

---

## 1. Tóm tắt kết quả kiểm chứng thật (Mục 5.3 — Bản tích hợp 4 thành viên)

| Hạng mục kiểm chứng | Lệnh thực thi | Kết quả thực tế |
| :--- | :--- | :--- |
| **Tách tầng kiến trúc (Mục 7)** | `rg` kiểm tra `#include` trong `src/domain/` và `src/presentation/` | **ĐẠT**: 0 include I/O hoặc tầng ngoài trong `src/domain/`; 0 include `infrastructure/` trong `src/presentation/`. |
| **Biên dịch sạch C++17 (Mục 5.3 #2)** | `cmake -S . -B build && cmake --build build` (`-std=c++17 -Wall -Wextra -Wpedantic`) | **ĐẠT**: 0 cảnh báo trên tất cả 4 target (`domain_core`, `infra_real`, `parking_app`, `parking_tests`). |
| **Bộ test tự động C++ (Mục 5.3 #1)** | `./build/parking_tests` | **ĐẠT**: **656 checks, 0 failures** (mốc ghép 4 thành viên 654 checks + 2 check biên tràn số doanh thu ca, mã thoát `0`). |
| **AddressSanitizer + UBSan (Mục 5.3 #3)** | `cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug && cmake --build build-debug && ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=print_stacktrace=1 ./build-debug/parking_tests` | **ĐẠT**: **656 checks, 0 failures**, 0 rò rỉ bộ nhớ, 0 use-after-free, 0 double-free, 0 UB. |
| **Lifetime Log MC2 (Mục 5.3 #4)** | Chạy `d5_mc2_lifetime_log_raii_va_thu_tu_huy` dưới ASan/UBSan (bổ trợ song song với log `MP-0001` của Pho trong `docs/d5_report_pho.md`) | **ĐẠT**: Thứ tự tạo/hủy ngược 3 tầng và RAII rollback khi ném ngoại lệ khớp 100% Ownership Map. |
| **Kiểm thử phần dịch C# (.NET 8)** | `dotnet test port_csharp/Parking.Translation.Tests` | **ĐẠT**: **Passed: 15/15, Failed: 0** (`SmokeTests` 3 + `ZoneTests` 12; sẵn sàng đón `Money`, `FeeSchedule`, `TicketPricingPolicy`). |

---

## 2. Ma trận ánh xạ Cam kết (P1) → Ca kiểm thử (phần sở hữu của Phong)

| Thành phần / Class | Cam kết cốt lõi (P1) | Ca hợp lệ | Ca biên | Ca cố tình vi phạm | Tệp kiểm thử |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **`CashEntry`** | `entryId > 0`, `amount > 0đ`, thẻ tháng `collectedAtGate == false`, so sánh theo giá trị | Tạo vé lượt & đăng ký thẻ tháng; kiểm tra `==` / `!=` | Khoản `0đ` bị bỏ qua ở `ParkingLot::recordGateCash` (không tạo bút toán) | `entryId = 0`, `amount = 0`, thẻ tháng nhưng `collectedAtGate = true` → ném `DomainError` | `tests/test_yc3.cpp`, `tests/test_phong_integration.cpp` |
| **`CashLedger`** | Chỉ thêm (`append-only`), `entryId` tăng nghiêm ngặt, lọc nửa khoảng `[from, to)` | Ghi nối tiếp id `1, 2`; `nextEntryId() == 3` | Mốc đúng `t1` (bao gồm) & đúng `t2` (loại trừ) trong `[t1, t2)` | Ghi `entryId = 2` trùng/nhỏ hơn cuối sổ; gọi `entriesIn(t3, t1)` (`to < from`) → ném `DomainError` | `tests/test_yc3.cpp` |
| **`ShiftReportData` & `ShiftReportGenerator`** | Đọc `const&`, cân bằng `carriedOver + entries - exits == remainingTotal == Σ zone`, `gate + management == total`, nửa khoảng `[start, end)`, `Preview` không đổi mốc ca, chống tràn tổng doanh thu | Tổng hợp 3 xe + 3 bút toán; xuất Console / `.txt` / `.csv`; chốt ca 1 sang ca 2 | Xe ra & khoản phạt đúng mốc `12:00:00` → tính cho ca 2; tồn cuối ca 1 (`2`) khớp tồn đầu ca 2 (`2`); cộng 2 khoản `LLONG_MAX/2 + 1000` gây tràn → ném `DomainError`, giữ mốc ca | Gọi `build` với mốc `< currentShiftStart`; exporter lỗi không làm đổi mốc ca | `tests/test_yc3.cpp`, `tests/test_phong_integration.cpp` |
| **`AtomicFileWriter`** | RAII `std::FILE*` + `.tmp`, cấm copy/move, `RejectIfExists` cấm ghi đè, `Replace` thay thế nguyên tử, hủy trước `commit()` xóa `.tmp` | Tạo mới `.txt` (`RejectIfExists`), ghi đè `lot_state.dat` (`Replace`) | Hủy đột ngột trước `commit()` & ném ngoại lệ giữa chừng → `.tmp` bị xóa, tệp gốc `V1` nguyên vẹn | Đường dẫn rỗng; ghi sau `commit()`; mở lại tệp đã tồn tại ở chế độ `RejectIfExists` → ném `IoError` | `tests/test_mc2.cpp`, `tests/test_phong_lifetime_mc2.cpp` |
| **`FileStorage`** | `loadSnapshot()` trả `std::nullopt` nếu chưa có tệp, trả `""` nếu tệp rỗng; `appendEvent` 1 dòng không rỗng, không `\n`/`\r`; đúng thứ tự `(snapshotPath, eventsPath)` | Ghi/đọc snapshot, ghi nối `events.log`, kiểm tra cả 2 constructor | Chưa có tệp (`nullopt`) vs tệp rỗng (`""`) phân biệt rõ | Đường dẫn rỗng (`IoError`); `appendEvent("")`, `"\n"`, `"\r"` (`DomainError`) | `tests/test_mc2.cpp` |
| **`SnapshotCodec` & `ParkingLot`** | Thoát `|` → `\|`, `\` → `\\`; nạp hỏng không phá trạng thái hiện tại (Strong Guarantee); lỗi ghi snapshot đánh dấu `lastSnapshotSaveFailed` | Lưu & khôi phục trọn `ParkingLot` qua `FileStorage` thật | Chuỗi chứa cả `|` và `\`; lần chạy đầu chưa có bản chụp (`false`) | Chuỗi thoát lẻ `\`, thiếu `FORMAT`/`SHIFT`, `FORMAT|99`, `CashCategory = 99`, `amount < 0`, lỗi `appendEvent` giả lập | `tests/test_phong_integration.cpp`, `tests/test_flow.cpp` |

---

## 3. Chứng minh sử dụng Fake viết tay (Mục 7.3 & Mục 18)

Mọi lớp fake trong `tests/fakes/` đều được dùng thật trong bộ test tự động (không có fake "để trưng"):

| Lớp Fake | Interface thay thế | Mục đích kiểm thử | Tệp test sử dụng thật |
| :--- | :--- | :--- | :--- |
| **`InMemoryStorage`** | `IStorage` | Kiểm thử `ParkingLot` và hợp đồng `IStorage` trên RAM; tiêm lỗi `setFailNextWrite` / `setFailNextSnapshotWrite` chứng minh Strong Guarantee & cờ `lastSnapshotSaveFailed` | `test_smoke.cpp`, `test_mc2.cpp`, `test_phong_integration.cpp`, `test_pho_lot.cpp`, `test_flow.cpp` |
| **`MemoryReportExporter`** | `IReportExporter` | Lưu lại `ShiftReportData` đã xuất trên RAM để kiểm chứng nội dung báo cáo không cần chạm ổ đĩa | `test_yc3.cpp`, `test_phong_integration.cpp`, `test_flow.cpp` |
| **`FailingReportExporter`** | `IReportExporter` | Luôn ném `IoError` khi xuất báo cáo để chứng minh lỗi I/O không làm thay đổi mốc ca (`currentShiftStart`) hay sổ sách | `test_yc3.cpp`, `test_phong_integration.cpp`, `test_flow.cpp` |
| **`FakeClock`, `RecordingNotifier`, `FailingNotifier`** | `IClock`, `INotifier` | Cố định mốc `2026-12-16`, tua giờ qua mốc `12:00:00` và `22:00:00`, cô lập lỗi kênh thông báo | `test_smoke.cpp`, `test_phong_integration.cpp`, `test_phong_lifetime_mc2.cpp`, `test_pho_yc4.cpp`, `test_flow.cpp` |

---

## 4. Ownership Map & Giải thích Lifetime Log MC2

### 4.1. Sơ đồ sở hữu (Ownership Map — đồng bộ toàn bộ `ParkingLot` sau tích hợp 4 thành viên)

```mermaid
flowchart TD
    Main["main() (Composition Root — sở hữu giá trị trên stack)"]
    Clock["SystemClock / FakeClock"]
    Storage["FileStorage (tạo AtomicFileWriter cục bộ theo RAII)"]
    Notifier["ConsoleNotifier / RecordingNotifier"]
    Lot["ParkingLot (sở hữu giá trị theo thứ tự khai báo)"]
    UI["ConsoleUI (quan sát ParkingLot&)"]

    Passes["1. MonthlyPassRegistry"]
    Cards["2. TicketCardPool"]
    Zones["3. array<Zone, 3>"]
    Sessions["4. SessionRegistry (unique_ptr<ParkingSession>)"]
    Holds["5. HoldRegistry"]
    Ledger["6. CashLedger"]
    Monitor["7. ZoneOccupancyMonitor (quan sát INotifier&)"]
    Scanner["8. OvernightScanner (quan sát const SessionRegistry&)"]
    Reports["9. ShiftReportGenerator (quan sát const SessionRegistry&, const CashLedger&)"]
    Writer["AtomicFileWriter (RAII trên stack: FILE* + .tmp)"]

    Main --> Clock
    Main --> Storage
    Main --> Notifier
    Main --> Lot
    Main --> UI

    Lot -. "quan sát (&)" .-> Clock
    Lot -. "quan sát (&)" .-> Storage
    Lot -. "quan sát (&)" .-> Notifier
    UI -. "quan sát (&)" .-> Lot

    Lot --> Passes
    Lot --> Cards
    Lot --> Zones
    Lot --> Sessions
    Lot --> Holds
    Lot --> Ledger
    Lot --> Monitor
    Lot --> Scanner
    Lot --> Reports

    Reports -. "chỉ đọc (const&)" .-> Sessions
    Reports -. "chỉ đọc (const&)" .-> Ledger
    Scanner -. "chỉ đọc (const&)" .-> Sessions
    Storage -- "tạo cục bộ trong saveSnapshot()" --> Writer
```

### 4.2. Giải thích log chạy thật (`docs/d5_lifetime_log_mc2_phong.txt`)
- **Kịch bản A (Thứ tự tạo & hủy ngược 3 tầng)**: `FakeClock` → `FileStorage` → `RecordingNotifier` → `ParkingLot` tạo tuần tự và hủy ngược LIFO (`ParkingLot` hủy trước hạ tầng). Bên trong `ParkingLot`, `reports_` khai báo sau `sessions_` và `ledger_` nên bị hủy trước hai sổ → không có tham chiếu treo.
- **Kịch bản B (RAII `AtomicFileWriter` unwind khi có ngoại lệ)**: `[CREATE]` mở `lot_state.dat.tmp` → `[THROW]` ném ngoại lệ trước `commit()` → `[DESTROY]` chạy trong stack unwinding tự đóng `FILE*` và xóa `.tmp` → `[CAUGHT]` xác nhận bản chụp cũ nguyên vẹn, 0 rò rỉ.
- Song song với kịch bản thẻ tháng `MP-0001` của Pho (xem `docs/d5_report_pho.md` mục 4), hai bản log bao phủ trọn vẹn cả **vòng đời thực thể nghiệp vụ** lẫn **vòng đời tài nguyên ngoài bộ nhớ (RAII tệp)**.

---

## 5. Cách tự chạy lại để tái lập bằng chứng D5

```bash
# 1. C++ bản thường + bản Debug (ASan + UBSan) trên Linux/WSL
cmake -S . -B build && cmake --build build && ./build/parking_tests
cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug && cmake --build build-debug && ./build-debug/parking_tests

# 2. C++ trên Windows PowerShell (toàn bộ bộ kiểm tra nhóm)
powershell -ExecutionPolicy Bypass -File .\build.ps1
powershell -ExecutionPolicy Bypass -File tools\check_all.ps1

# 3. Phần dịch C# (.NET 8 + xUnit)
dotnet test port_csharp/Parking.Translation.Tests
```
