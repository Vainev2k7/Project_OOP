# Hệ thống Quản lý Bãi xe Trường học – Phần YC3 & MC2 (OOPR230279)

Tài liệu này mô tả cấu trúc mã nguồn, cách biên dịch/kiểm thử, **lý do lựa chọn từng kỹ thuật thiết kế**, và **mức độ đáp ứng các yêu cầu bắt buộc của Hồ sơ Thiết kế D3** cho cụm **YC3 (Báo cáo ca & Xuất tệp an toàn)** và **MC2 (Vòng đời, sở hữu & RAII)** do **Trần Nguyên Phong** phụ trách.

---

## 1. Cấu trúc thư mục hiện tại

Bố cục bám sát kiến trúc 3 tầng (tách biệt hoàn toàn **Domain Core** khỏi **Infrastructure** và **Tests**):

```text
do-an-oop/                      # Khuyến nghị đặt tên không dấu, không khoảng trắng
├── domain/                     # [Tầng Domain Core] Thuần nghiệp vụ, cấm I/O thật
│   ├── Types.h                 # Kiểu dùng chung: SessionId, ZoneType, ExitReason
│   ├── Money.h                 # (Stub tạm) Value object số tiền >= 0
│   ├── DateTime.h              # (Stub tạm) Value object ngày giờ so sánh được
│   ├── SessionRegistry.h       # (Stub tạm) ParkingSession & SessionRegistry
│   ├── CashEntry.h             # Value object ghi nhận 1 khoản tiền đã thu
│   ├── CashLedger.h            # Sổ thu tiền chỉ thêm (append-only)
│   ├── ShiftReportData.h       # Value object 3 phần biên bản bàn giao ca
│   ├── IReportExporter.h       # Interface cô lập định dạng xuất báo cáo
│   └── ShiftReportGenerator.h  # Dịch vụ tổng hợp số liệu ca nối tiếp [start, end)
├── infrastructure/             # [Tầng Infrastructure] Quản lý tài nguyên & I/O thật
│   ├── AtomicFileWriter.h      # Lớp RAII ghi tệp tạm, chống mất/ghi đè dữ liệu
│   └── ReportExporters.h       # 3 exporter thật (Console, .txt, .csv) + 2 fake test
└── tests/
    └── test_yc3.cpp            # Bộ unit test tự động cho YC3 & AtomicFileWriter
```

> **Lưu ý khi ghép vào dự án chung của nhóm:**
> - Thay 3 tệp stub tạm (`Money.h`, `DateTime.h`, `SessionRegistry.h`) bằng bản chính thức của thành viên phụ trách (đặc biệt để bỏ `#include <cstdio>` khỏi `domain/DateTime.h`).
> - Tách 2 lớp fake (`MemoryReportExporter`, `FailingReportExporter`) sang `tests/fakes/` để tầng chạy thật không lẫn mã giả lập.
> - Bổ sung `IStorage` (`domain/`), `FileStorage` (`infrastructure/`) và `InMemoryStorage` (`tests/fakes/`) để hoàn thiện trọn vẹn phần MC2.

---

## 2. Cách biên dịch và chạy kiểm thử (D4 & D5)

Mở terminal tại thư mục gốc của dự án:

**Trên WSL (Ubuntu), Linux hoặc macOS (khuyến nghị để chạy Sanitizer cho D5):**
```bash
g++ -std=c++17 -Wall -Wextra -g -fsanitize=address,undefined tests/test_yc3.cpp -o test_yc3 && ./test_yc3
```

**Trên Windows (MinGW / PowerShell):**
```powershell
g++ -std=c++17 -Wall -Wextra tests/test_yc3.cpp -o test_yc3.exe
.\test_yc3.exe
```

**Kết quả mong đợi:** Không có cảnh báo biên dịch, không có lỗi bộ nhớ/UB từ sanitizer, và in ra:
```text
All YC3 tests passed!
```

---

## 3. Giải thích vì sao chọn các kỹ thuật hiện tại

| Kỹ thuật được chọn | Áp dụng ở đâu | Vì sao chọn kỹ thuật này (lợi ích & phương án thay thế đã loại) |
| :--- | :--- | :--- |
| **`#ifndef / #define / #endif`** | Toàn bộ tệp `.h` | Tuân thủ chuẩn ISO C++17 100%, không phụ thuộc hành vi riêng của trình biên dịch; quy ước tên `PARKING_<TANG>_<TEN_TEP>_H` giúp không bao giờ trùng macro giữa các thành viên. |
| **Đọc trực tiếp từ sổ qua `const&` (Quyết định D1)** | `ShiftReportGenerator` giữ `const SessionRegistry&` và `const CashLedger&` | Giữ sổ sách là **nguồn sự thật duy nhất (single source of truth)**. Loại bỏ phương án đếm theo sự kiện (`ShiftCounters`) vì dễ lệch số khi nạp lại dữ liệu và buộc `ParkingLot` phải gọi bộ đếm ở mọi thao tác. |
| **Nửa khoảng thời gian `[shiftStart, shiftEnd)`** | `CashLedger::entriesIn`, `ShiftReportGenerator::build` | Đảm bảo các ca nối tiếp nhau (`[06:00, 12:00)`, `[12:00, 18:00)`) **không chồng lấn, không bỏ sót**. Xe ra đúng `12:00:00` thuộc ca 2; tồn cuối ca trước luôn khớp tồn đầu ca sau. |
| **`std::optional<SessionId>`** | `CashEntry::sessionId_` | Diễn đạt tường minh khoản thu có thể không gắn với lượt gửi (như thu thẻ tháng tại quản lý). Tránh dùng giá trị ma thuật `0`/`-1` và tránh cấp phát heap lãng phí bằng `unique_ptr<SessionId>` hoặc làm mất tính copy của Value Object. |
| **Value Object + Constructor `private` + `friend`** | `CashEntry`, `ShiftReportData` | Bảo vệ cam kết ngay từ lúc tạo (không setter). Riêng `ShiftReportData` chỉ cho `ShiftReportGenerator` khởi tạo và tự kiểm tra lại bất biến cân bằng xe + doanh thu trong constructor. |
| **Nạp chồng toán tử + `std::tuple`** | `DateTime` (`==`, `!=`, `<`, `<=`, `>`, `>=`) | Tận dụng thứ tự từ điển từ năm → giây của `std::tuple` để viết gọn 6 phép so sánh, không phải lồng nhiều câu `if / else if` dễ nhầm dấu. |
| **Đa hình qua interface thuần (`virtual ... = 0` + `virtual ~Base() = default;`)** | `IReportExporter` (truyền theo lời gọi `IReportExporter&`) | Đảo chiều phụ thuộc để **Domain Core không chứa mã I/O**. Cho phép chọn định dạng (`.txt`, `.csv`, console) lúc chạy, thay bằng Fake khi test (`FailingReportExporter`), và đảm bảo hủy đúng lớp con khi dùng qua con trỏ lớp cơ sở. Không dùng `switch` theo định dạng hay `template` (ngoài phạm vi đồ án). |
| **RAII tự quản (`= delete` copy/move, destructor `noexcept`)** | `AtomicFileWriter` | Ngoại lệ duy nhất của **Rule of Zero** trong dự án. Ghi dữ liệu ra tệp `.tmp` trước, chỉ đổi tên khi `commit()`; nếu ném lỗi giữa chừng, destructor tự đóng `FILE*` và xóa tệp `.tmp` (dùng `std::error_code` để không ném ngoại lệ khi unwind stack). |
| **`enum class WriteMode`** | `AtomicFileWriter` (`CreateNewOnly`, `ReplaceExisting`) | Tái sử dụng cùng một lớp RAII cho hai nhu cầu trái ngược: **cấm ghi đè** báo cáo ca cũ (`CreateNewOnly`, YC3) và **cho phép ghi đè** snapshot trạng thái bãi (`ReplaceExisting`, MC2). |
| **Rule of Zero** | `CashEntry`, `CashLedger`, `ShiftReportData`, `ShiftReportGenerator` | Không tự viết destructor/copy/move cho các lớp không quản lý tài nguyên thô, giúp code ngắn gọn và giảm tối đa lỗi quản lý bộ nhớ. |

---

## 4. Đối chiếu các yêu cầu bắt buộc của D3

Bảng dưới đây kiểm chứng cách cụm **YC3 + MC2** đáp ứng đúng bộ yêu cầu của **Hồ sơ Thiết kế D3** (theo đề cương OOPR230279):

| Yêu cầu của D3 | Cách đáp ứng trong cụm YC3 & MC2 |
| :--- | :--- |
| **P1 – Cam kết (Invariants)** | Mọi class quan trọng đều ghi rõ cam kết ở đầu tệp `.h` và kiểm tra trong constructor/thao tác: `CashEntry` (`entryId > 0`, `amount > 0`, khoản thẻ tháng `collectedAtGate == false`); `CashLedger` (chỉ thêm, `entryId` tăng dần); `ShiftReportData` (`carriedOver + entries - exits == remainingTotal == Σ remainingByZone`, `gateRevenue <= totalRevenue`); `ShiftReportGenerator` (ca nối tiếp `[start, end)`, `Preview` không đổi mốc ca). |
| **P2 – Trách nhiệm & Cohesion** | `ShiftReportGenerator` chỉ tổng hợp số liệu; việc định dạng và ghi tệp ủy thác hoàn toàn cho `IReportExporter` (tell-don't-ask); `AtomicFileWriter` chỉ đảm nhận ghi tệp nguyên tử. Không có logic nghiệp vụ nào rò rỉ ra exporter hay lớp lưu trữ. |
| **P3 – Vòng đời & Sở hữu** | `CashEntry`, `ShiftReportData` là **Value Object** (copy được, lưu theo giá trị). `ShiftReportGenerator` là dịch vụ miền chỉ đọc qua `const&`. Trong `ParkingLot`, `sessions_` và `ledger_` được khai báo **trước** `reports_` để đảm bảo `reports_` luôn bị hủy trước hai sổ nó quan sát (không tham chiếu treo). |
| **P4 – Quan hệ giữa các class** | - *Composition:* `CashLedger` sở hữu `vector<CashEntry>`; `ParkingLot` sở hữu `CashLedger`, `ShiftReportGenerator`.<br>- *Association (chỉ đọc):* `ShiftReportGenerator` → `const SessionRegistry&`, `const CashLedger&`.<br>- *Dependency (theo lời gọi):* `ShiftReportGenerator` ⇢ `IReportExporter&`.<br>- *Thực thi interface ("là-một"):* `ConsoleReportExporter`, `TextFileExporter`, `CsvReportExporter`, `MemoryReportExporter`, `FailingReportExporter` kế thừa `public`, `final` từ `IReportExporter`. |
| **P5 – Biến thiên & Phụ thuộc** | Tách trục thay đổi *định dạng xuất báo cáo* ra sau `IReportExporter`, giúp thêm định dạng mới (JSON, Markdown...) mà không sửa `ShiftReportGenerator`. Tách phụ thuộc kiểm thử bằng 2 bản fake viết tay (`MemoryReportExporter`, `FailingReportExporter`). |
| **Kiến trúc 3 tầng** | Các tệp trong `domain/` (`CashEntry.h`, `CashLedger.h`, `ShiftReportData.h`, `IReportExporter.h`, `ShiftReportGenerator.h`) không `#include <iostream>`, `<fstream>`, `<cstdio>`, `<filesystem>`, `<chrono>` hay `<ctime>`. |
| **Quyết định cạnh tranh (D1 vs D2)** | **Chọn D1 (Đọc lại từ sổ khi xuất)** thay vì **D2 (Bộ đếm theo sự kiện)**.<br>- *Đánh đổi:* Tốn chi phí quét lại danh sách mỗi lần xuất và phụ thuộc thứ tự khai báo thành viên trong `ParkingLot`.<br>- *Điều kiện không còn đúng:* Khi lịch sử lượt gửi lớn đến mức quét lại chậm rõ rệt hoặc dữ liệu cũ bị lưu trữ ra khỏi RAM. |
| **Kiểm thử & An toàn (D5)** | `tests/test_yc3.cpp` phủ đủ ca hợp lệ, ca biên (`11:59:59` vs `12:00:00`), ca vi phạm (`amount == 0`, khoản thẻ tháng thu tại cổng, `entryId` trùng, ghi đè tệp báo cáo), test dùng Fake (`FailingReportExporter`), và test rollback RAII của `AtomicFileWriter` khi ném ngoại lệ trước `commit()`. |

---

## 5. Quy trình chốt ca an toàn khi ghép vào `ParkingLot`

Khi tích hợp vào `ParkingLot::exportShiftReport(ReportMode mode, IReportExporter& exporter)`, luôn giữ đúng thứ tự sau để bảo toàn dữ liệu:

1. Lấy `now = clock_.now()`.
2. Gọi `auto data = reports_.build(mode, now);` (chưa đổi trạng thái).
3. Gọi `reports_.exportTo(data, exporter);` — nếu trùng tên tệp hoặc lỗi đĩa, hàm ném ngoại lệ ngay tại đây; mốc ca và sổ sách không đổi.
4. Chỉ khi `mode == ReportMode::CloseShift`: gọi `storage_.appendEvent(...)` (điểm cam kết) → `reports_.closeShift(now)` → `storage_.saveSnapshot(...)`.