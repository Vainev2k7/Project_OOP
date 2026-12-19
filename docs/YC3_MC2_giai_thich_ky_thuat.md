# YC3 & MC2 — Giải thích kỹ thuật và đối chiếu D3 (Trần Nguyên Phong)

## 1. Giải thích vì sao chọn các kỹ thuật hiện tại

| Kỹ thuật được chọn | Áp dụng ở đâu | Vì sao chọn kỹ thuật này (lợi ích & phương án thay thế đã loại) |
| :--- | :--- | :--- |
| **`#ifndef / #define / #endif`** | Toàn bộ tệp `.h` | Tuân thủ chuẩn ISO C++17 100%, không phụ thuộc hành vi riêng của trình biên dịch; quy ước tên `PARKING_<TANG>_<TEN_TEP>_H` giúp không bao giờ trùng macro giữa các thành viên. |
| **Đọc trực tiếp từ sổ qua `const&` (Quyết định D1)** | `ShiftReportGenerator` giữ `const SessionRegistry&` và `const CashLedger&` | Giữ sổ sách là **nguồn sự thật duy nhất (single source of truth)**. Loại bỏ phương án đếm theo sự kiện (`ShiftCounters`) vì dễ lệch số khi nạp lại dữ liệu và buộc `ParkingLot` phải gọi bộ đếm ở mọi thao tác. |
| **Nửa khoảng thời gian `[shiftStart, shiftEnd)`** | `CashLedger::entriesIn`, `ShiftReportGenerator::build` | Đảm bảo các ca nối tiếp nhau (`[06:00, 12:00)`, `[12:00, 18:00)`) **không chồng lấn, không bỏ sót**. Xe ra đúng `12:00:00` thuộc ca 2; tồn cuối ca trước luôn khớp tồn đầu ca sau. |
| **`std::optional<SessionId>` & `std::optional<std::string>`** | `CashEntry::sessionId_`, `IStorage::loadSnapshot()` | Diễn đạt tường minh trạng thái "không có giá trị" (khoản thu thẻ tháng không gắn lượt gửi; chưa có tệp snapshot lần đầu). Tránh giá trị ma thuật `0`/`-1` và phân biệt rõ tệp rỗng `""` với việc chưa có tệp. |
| **Value Object + Constructor `private` + `friend`** | `CashEntry`, `ShiftReportData` | Bảo vệ cam kết ngay từ lúc tạo (không setter). Riêng `ShiftReportData` chỉ cho `ShiftReportGenerator` khởi tạo và tự kiểm tra lại bất biến cân bằng xe + doanh thu trong constructor. |
| **Nạp chồng toán tử + `std::tuple`** | `DateTime` (`==`, `!=`, `<`, `<=`, `>`, `>=`) | Tận dụng thứ tự từ điển từ năm → giây của `std::tuple` để viết gọn 6 phép so sánh, không phải lồng nhiều câu `if / else if` dễ nhầm dấu. |
| **Đa hình qua interface thuần (`virtual ... = 0` + `virtual ~Base() = default;`)** | `IReportExporter` (YC3), `IStorage` (MC2) | Đảo chiều phụ thuộc để **Domain Core không chứa mã I/O**. Cho phép chọn định dạng (`.txt`, `.csv`, console) lúc chạy, thay bằng Fake khi test (`FailingReportExporter`, `InMemoryStorage`), và hủy đúng lớp con. |
| **Constructor/assignment `protected` ở interface** | `IStorage` | Ngăn hiện tượng cắt đối tượng (*object slicing*) khi vô tình copy/gán qua tham chiếu lớp cơ sở, nhưng vẫn giữ Rule of Zero cho các lớp con cài đặt `IStorage`. |
| **RAII tự quản (`= delete` copy/move, destructor `noexcept`)** | `AtomicFileWriter` | Ngoại lệ duy nhất của **Rule of Zero**. Ghi dữ liệu ra tệp `.tmp` trước, chỉ đổi tên khi `commit()`; nếu ném lỗi giữa chừng, destructor tự đóng `FILE*` và xóa tệp `.tmp` (dùng `std::error_code` để không ném ngoại lệ khi unwind stack). |
| **`enum class WriteMode`** | `AtomicFileWriter` (`CreateNewOnly`, `ReplaceExisting`) | Tái sử dụng cùng một lớp RAII cho hai nhu cầu trái ngược: **cấm ghi đè** báo cáo ca cũ (`CreateNewOnly`, YC3) và **cho phép ghi đè** snapshot trạng thái bãi (`ReplaceExisting`, MC2). |
| **Rule of Zero** | `CashEntry`, `CashLedger`, `ShiftReportData`, `ShiftReportGenerator`, `FileStorage` | Không tự viết destructor/copy/move cho các lớp không quản lý tài nguyên thô. Riêng `FileStorage` chỉ giữ 2 đường dẫn và tạo `std::ifstream`/`std::ofstream`/`AtomicFileWriter` cục bộ trong từng hàm. |

---

## 2. Đối chiếu các yêu cầu bắt buộc của D3

Bảng dưới đây kiểm chứng cách cụm **YC3 + MC2** đáp ứng đúng bộ yêu cầu của **Hồ sơ Thiết kế D3** (theo đề cương OOPR230279):

| Yêu cầu của D3 | Cách đáp ứng trong cụm YC3 & MC2 |
| :--- | :--- |
| **P1 – Cam kết (Invariants)** | Mọi class quan trọng đều ghi rõ cam kết ở đầu tệp `.h` và kiểm tra trong constructor/thao tác: `CashEntry` (`entryId > 0`, `amount > 0`, khoản thẻ tháng `collectedAtGate == false`); `CashLedger` (chỉ thêm, `entryId` tăng dần); `ShiftReportData` (`carriedOver + entries - exits == remainingTotal == Σ remainingByZone`, `gateRevenue <= totalRevenue`); `ShiftReportGenerator` (ca nối tiếp `[start, end)`, `Preview` không đổi mốc ca); `IStorage`/`FileStorage` (bản ghi sự kiện 1 dòng logic không rỗng, không chứa `\n`/`\r`, không để lại `.tmp`). |
| **P2 – Trách nhiệm & Cohesion** | `ShiftReportGenerator` chỉ tổng hợp số liệu; việc định dạng và ghi tệp ủy thác hoàn toàn cho `IReportExporter`; `AtomicFileWriter` chỉ đảm nhận ghi tệp nguyên tử; `FileStorage` chỉ đọc/ghi `events.log` và `lot.dat`. Không có logic nghiệp vụ nào rò rỉ ra tầng Infrastructure hay Presentation. |
| **P3 – Sở hữu & Vòng đời** | `ParkingLot` sở hữu giá trị `SessionRegistry`, `CashLedger`, `ShiftReportGenerator` (khai báo `reports_` **sau** hai sổ để đảm bảo hủy trước, không tham chiếu treo). `AtomicFileWriter` và các stream trong `FileStorage` là biến cục bộ trên stack, tự giải phóng qua RAII khi thoát scope hoặc ném ngoại lệ. |
| **P4 – Phụ thuộc & Tách tầng** | Domain Core (`CashEntry`, `CashLedger`, `ShiftReportData`, `ShiftReportGenerator`, `IReportExporter`, `IStorage`) chỉ phụ thuộc lẫn nhau và thư viện chuẩn phi-I/O. I/O thật nằm gọn ở `infrastructure/`, bản fake nằm ở `tests/fakes/`. |
| **P5 – Khả năng kiểm thử & Fake** | Tách `IReportExporter` và `IStorage` giúp kiểm thử toàn bộ ca hợp lệ, ca biên giao ca `12:00:00`, ca vi phạm dữ liệu và kịch bản lỗi ghi đĩa mà không cần chạm ổ cứng thật (dùng `FailingReportExporter` và `InMemoryStorage` với cờ `failNextWrite`). |
