# Nhật ký Debug cá nhân (D5) — Trần Nguyên Phong

> **Phạm vi phụ trách**: YC3 (Báo cáo bàn giao ca đa định dạng), MC2 (RAII `AtomicFileWriter`, `FileStorage`, vòng đời `ParkingLot`, build & `main.cpp`), dựng khung C# (`port_csharp/`).
> **Mục đích theo OOPR230279 (Mục 5.3, Mục 15, Mục 17)**: Ghi lại các sự cố kỹ thuật thực tế đã gặp (đặc biệt về vòng đời, sở hữu, tách tầng và tích hợp đa thành viên), quá trình chẩn đoán, cách sửa và ca test khóa lỗi (*regression test*).

---

## Sự cố #1 — Giữ an toàn vòng đời tham chiếu `const&` & Strong Guarantee khi `ParkingLot::loadFromStorage()` gặp tệp hỏng (MC2 / CLO3–CLO4)

- **Bối cảnh**: Theo Quyết định cạnh tranh D, `ShiftReportGenerator` không sở hữu dữ liệu mà giữ hai tham chiếu quan sát `const SessionRegistry& sessions_` và `const CashLedger& ledger_` nằm bên trong `ParkingLot`.
- **Triệu chứng & Bế tắc**:
  1. Vì `ShiftReportGenerator` có thành viên tham chiếu (`const&`), lớp này **không có toán tử gán (`operator=`)**, nên khi viết `ParkingLot::loadFromStorage()` không thể gán lại `reports_ = ShiftReportGenerator(...)`.
  2. Nếu xóa trực tiếp `sessions_` và `ledger_` rồi nạp từng dòng từ tệp `lot_state.dat`, chỉ cần dòng thứ 5 trong tệp bị hỏng (ví dụ sai `CashCategory` hoặc `entryId` không tăng dần), `ParkingLot` sẽ bị bỏ lại ở **trạng thái dở dang mất dữ liệu cũ** (vi phạm Strong Guarantee của MC1/MC2).
  3. Nếu khai báo `reports_` trước `sessions_` hoặc `ledger_` trong `ParkingLot.h`, khi `ParkingLot` hủy theo thứ tự ngược, `sessions_`/`ledger_` bị hủy trước trong khi `reports_` vẫn còn giữ tham chiếu tới chúng (nguy cơ tham chiếu treo).
- **Chẩn đoán nguyên nhân**:
  - Cần giữ nguyên địa chỉ vùng nhớ của `this->sessions_` và `this->ledger_` trong suốt vòng đời `ParkingLot` để hai `const&` bên trong `reports_` luôn hợp lệ.
  - Mọi kiểm tra định dạng và bất biến phải chạy trên đối tượng tạm cục bộ trước khi chạm vào trạng thái thật.
- **Cách khắc phục**:
  1. Khóa chặt thứ tự khai báo thành viên trong `src/domain/ParkingLot.h`: `sessions_` → `ledger_` → `reports_` (đảm bảo `reports_` luôn bị hủy đầu tiên).
  2. Trong `ParkingLot::loadFromStorage()` (`src/domain/ParkingLot.cpp`): dựng `SessionRegistry restoredSessions` và `CashLedger restoredLedger` cục bộ, nạp & kiểm tra toàn bộ bất biến (`ParkingSession`, `CashEntry`, thứ tự `entryId`). Chỉ sau khi tất cả hợp lệ mới `std::move` vào `sessions_` và `ledger_` tại chỗ (địa chỉ hai sổ không đổi → tham chiếu trong `reports_` vẫn hợp lệ) và gọi `reports_.restoreShiftStart(data.shiftStart)`.
- **Kiểm chứng & Test khóa lỗi**:
  - Thêm ca test `phong_parking_lot_file_storage_roundtrip_va_corrupt_snapshot` trong `tests/test_phong_integration.cpp` (ghi tệp `lot_state.dat` sai `CashCategory = 99`, kiểm chứng `loadFromStorage()` ném `DomainError` và trạng thái cũ của `lot2` còn nguyên 2 bút toán).
  - Thêm `d5_mc2_lifetime_log_raii_va_thu_tu_huy` trong `tests/test_phong_lifetime_mc2.cpp` và chạy sạch dưới `-fsanitize=address,undefined` (`ASAN_OPTIONS=detect_leaks=1`).

---

## Sự cố #2 — Ngược thứ tự tham số constructor `FileStorage` khi hợp nhất `src/infra/` vào `src/infrastructure/`

- **Bối cảnh**: Nhánh cá nhân ban đầu của mình dùng thư mục `src/infra/FileStorage.h`, còn nhánh chung `group/main` dùng `src/infrastructure/FileStorage.h` + `src/main.cpp`.
- **Triệu chứng & Bế tắc**:
  - Trong `src/main.cpp` (từ `group/main`), hạ tầng được khởi tạo theo thứ tự:
    `parking::infra::FileStorage storage("data/lot_state.dat", "data/events.log");` (`snapshotPath` trước, `eventsPath` sau).
  - Trong bản cũ `src/infra/FileStorage.h`, constructor 2 tham số lại nhận `(eventsPath, snapshotPath)` — **bị ngược hoàn toàn**!
  - Nếu ghép mà không rà từng chữ ký, mỗi lần gọi `saveSnapshot()` sẽ dùng `AtomicFileWriter(..., OverwriteMode::Replace)` **ghi đè xóa sạch `events.log`**, còn `appendEvent()` lại nối log vào `lot_state.dat` làm hỏng hoàn toàn tệp bản chụp!
- **Chẩn đoán nguyên nhân**: Hai nhánh phát triển song song cùng có 2 tham số cùng kiểu `std::filesystem::path` / `std::string` nên trình biên dịch **không hề báo lỗi biên dịch** khi truyền ngược thứ tự.
- **Cách khắc phục**:
  - Hợp nhất duy nhất vào `src/infrastructure/FileStorage.h/.cpp` và xóa hẳn thư mục `src/infra/`.
  - Chuẩn hóa constructor 2 tham số theo đúng hợp đồng `main.cpp`: `FileStorage(std::filesystem::path snapshotPath, std::filesystem::path eventsPath)`, đồng thời giữ constructor 1 tham số `explicit FileStorage(std::filesystem::path dataDir = "data")`.
- **Kiểm chứng & Test khóa lỗi**:
  - Bổ sung kiểm tra `CHECK_EQ(explicitStorage.snapshotPath(), explicitSnap)` và `CHECK_EQ(explicitStorage.eventsPath(), explicitEvents)` trong `tests/test_mc2.cpp` để khóa chặt thứ tự tham số.

---

## Sự cố #3 — Xung đột merge `group/main`, trùng hàm `int main()` và mâu thuẫn lớp `DateTime` không dùng `<ctime>`

- **Bối cảnh**: Khi tạo nhánh test và kéo `group/main`, 5 tệp bị xung đột (`README.md`, `IStorage.h`, `IReportExporter.h`, `InMemoryStorage.h`, `TestHarness.h`), đồng thời biên dịch CMake thất bại hàng loạt.
- **Triệu chứng & Bế tắc**:
  1. `CMakeLists.txt` và `build.ps1` gom toàn bộ `tests/*.cpp` vào 1 file thực thi `parking_tests`, nên `test_mc2.cpp` và `test_yc3.cpp` (vốn viết độc lập có `int main()`) bị lỗi linker `multiple definition of 'main'` với `test_main.cpp`.
  2. `src/domain/value/DateTime.h` trên `main` chỉ có `DateTime(std::int64_t epochSeconds)` và `epochSeconds()` (cho `SystemClock` và `FakeClock`), trong khi YC3 cần `DateTime(y, m, d, h, m, s)`, `toString()`, `>=`, `<=`, `>`.
  3. Theo quy tắc kiến trúc 3 tầng (Mục 7), `src/domain/` **bị cấm tuyệt đối** `#include <ctime>`, `<chrono>`, `<cstdio>`, `<sstream>` nên không thể dùng `std::mktime` hay `std::strftime` để đổi ngày giờ.
- **Cách khắc phục**:
  1. Chuyển `test_mc2.cpp` và `test_yc3.cpp` sang dùng `TEST_CASE` + hàm `int test_mc2()` / `int test_yc3()` gọi từ `tests/test_main.cpp`, hợp nhất `TestHarness.h` và `InMemoryStorage.h` (hỗ trợ cả `failNextWrite` công khai của `test_smoke.cpp` và `setFailNextWrite`/`setFailNextSnapshotWrite` của MC2).
  2. Cài đặt chuyển đổi qua lại giữa lịch dương `(year, month, day)` và số ngày Unix (`daysFromCivil` / `civilFromDays` của Howard Hinnant) hoàn toàn bằng số học nguyên thuần trong `src/domain/value/DateTime.h` (chỉ include `<cstdint>`, `<cstddef>`, `<string>`, `"domain/common/DomainError.h"`).
  3. Bổ sung `.gitignore` và xóa `build/`, `test_mc2.exe`, `test_yc3.exe` để tệp biên dịch không gây xung đột Git lặp lại.
- **Kiểm chứng**:
  - Kiểm tra tự động bằng `rg` xác nhận 0 include bị cấm trong `src/domain/` và 0 include `infrastructure/` trong `src/presentation/`.
  - Toàn bộ `parking_tests` và `parking_app` biên dịch sạch với `-std=c++17 -Wall -Wextra -Wpedantic` (0 cảnh báo).

---

## Sự cố #4 — Ca biên nửa khoảng `[start, end)` cùng giây trên `SystemClock` & môi trường chạy Windows

- **Bối cảnh**: Chạy kiểm thử kịch bản 3 tầng tự động bằng cách đẩy lệnh liên tiếp vào `stdin` của `parking_app`, và chạy `.\build.ps1` trên Windows PowerShell.
- **Triệu chứng**:
  1. Khi đẩy lệnh ghi thu (`4000đ`, `50000đ`) và lệnh xem báo cáo ca liền nhau trong cùng 1 giây (`12:59:06`), báo cáo in ra `Tong doanh thu: 0` dù 2 bút toán đã ghi vào `CashLedger` và `lot_state.dat` thành công.
  2. Trên Windows PowerShell tại đường dẫn `D:\Đồ án oop`, lệnh `.\build.ps1` bị chặn bởi `PSSecurityException` (script chưa ký số) và đường dẫn có dấu/khoảng trắng tiềm ẩn lỗi `std::filesystem`.
- **Chẩn đoán & Bài học**:
  - Báo cáo hiển thị `0` **không phải lỗi**, mà là hành vi đúng của quy tắc nửa khoảng `[shiftStart, shiftEnd)` (`entry.time() >= start && entry.time() < end`): khi `start == entryTime == end == 12:59:06`, nửa khoảng `[t, t)` rỗng nên chưa tính vào ca đó cho đến mốc giây tiếp theo (`t + 1`). Điều này giải thích rõ vì sao unit test **bắt buộc dùng `FakeClock`** thay vì `SystemClock` để kiểm soát chính xác mốc thời gian (Mục 7.3 PDF).
  - Trên Windows, khắc phục bằng `powershell -ExecutionPolicy Bypass -File .\build.ps1` (hoặc `Unblock-File` + `Set-ExecutionPolicy -Scope CurrentUser RemoteSigned`) và đặt thư mục repo ở đường dẫn không dấu (ví dụ `D:\do-an-oop`).
