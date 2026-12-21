# Hồ sơ Biện minh Thiết kế cá nhân (D3) — Trần Nguyên Phong

> **Phạm vi sở hữu**: **YC3** (Báo cáo bàn giao ca đa định dạng), **MC2** (RAII tệp `AtomicFileWriter`, lưu trữ bền vững `FileStorage`, kiến trúc build & `main.cpp`), **Quyết định cạnh tranh D** (`ShiftReportGenerator` đọc trực tiếp từ sổ qua `const&`), và khung dịch **C# (.NET 8)** (`port_csharp/`).
> **Đối chiếu mã nguồn**: khớp 1–1 với nhánh tích hợp 4 thành viên (`src/domain/`, `src/infrastructure/`, `src/presentation/`, `port_csharp/`).

---

## 1. Phân tích P1 (Cam kết) & P2 (Trách nhiệm) cho cụm class sở hữu

| Class / Interface | Tầng | P1 — Cam kết (Invariant) & Nơi thiết lập | P2 — Trách nhiệm duy nhất (Cohesion) & Điều KHÔNG làm |
| :--- | :--- | :--- | :--- |
| **`CashEntry`** | Domain (Value) | `entryId_ > 0`; `amount_.vnd() > 0` (không tạo bút toán `0đ`); khoản thẻ tháng bắt buộc `collectedAtGate_ == false`. Kiểm tra ngay trong constructor; bất biến hoàn toàn (không setter), có `==`/`!=`. | Biểu diễn một khoản thu bất biến. Không tự ghi sổ, không tự định dạng ra chuỗi tệp. |
| **`CashLedger`** | Domain (Entity) | Sổ chỉ thêm (*append-only*), xóa copy (`= delete`); `entryId` tăng nghiêm ngặt; `entriesIn(from, to)` đòi hỏi `to >= from` và lọc đúng nửa khoảng `[from, to)`. | Lưu trữ và truy vấn lịch sử thu tiền. Không tính phí, không xuất báo cáo, không chạm tệp. |
| **`ShiftReportData`** | Domain (Value) | Constructor `private` + `friend class ShiftReportGenerator`. Kiểm tra `shiftEnd >= shiftStart`, mọi số lượng `>= 0`, `carriedOver + entries - exits == remainingTotal == Σ remainingByZone`, `gateRevenue + managementRevenue == totalRevenue`, tổng phân loại lượt ra `== exits`. | Đóng gói kết quả báo cáo ca bất biến để truyền sang exporter. Không tự quét sổ hay tự định dạng `.txt`/`.csv`. |
| **`ShiftReportGenerator`** | Domain (Service) | Đọc qua `const SessionRegistry&` và `const CashLedger&` (không sở hữu); nửa khoảng `[currentShiftStart_, at)` liên tiếp; `Preview` không đổi mốc ca; `closeShift(at)` chỉ chấp nhận `at >= currentShiftStart_`. | Tổng hợp số liệu ca từ nguồn sự thật duy nhất và ủy thác xuất qua `IReportExporter`. Không biết định dạng `.txt`/`.csv` hay đường dẫn đĩa. |
| **`IReportExporter`** | Domain (Port) | Interface thuần (`virtual ~IReportExporter() = default`), `protected` copy/move chống *object slicing*; không làm thay đổi trạng thái nghiệp vụ. | Cô lập định dạng xuất báo cáo khỏi Domain Core. |
| **`IStorage`** | Domain (Port) | Interface thuần, `protected` copy/move chống slicing; `appendEvent` nhận 1 dòng logic không rỗng/không xuống dòng; `saveSnapshot` ghi nguyên tử; `loadSnapshot() const` phân biệt `std::nullopt` (chưa có tệp) với `""` (tệp rỗng). | Cô lập cơ chế lưu trữ bền vững khỏi Domain Core. |
| **`LotSnapshotData` & `SnapshotCodec`** | Domain (Value/Codec) | Mã hóa/giải mã văn bản UTF-8 phân tách `|` (thoát `|` → `\|`, `\` → `\\`); mọi dòng sai phiên bản, thiếu `FORMAT`/`SHIFT`, sai số trường hay chuỗi thoát hỏng đều ném `DomainError` (không tự ý lọc bỏ bản ghi sai). | Chuyển đổi dữ liệu ảnh chụp giữa bộ nhớ Domain và chuỗi văn bản. Không mở/đóng tệp thật. |
| **`AtomicFileWriter`** | Infrastructure (RAII) | Ngoại lệ có lý do của Rule of Zero: quản lý `std::FILE*` và `.tmp`; cấm copy/move (`= delete`); chỉ đổi tên khi `commit()`; destructor `noexcept` tự đóng `FILE*` và xóa `.tmp` nếu chưa `commit()`. | Bảo đảm ghi tệp nguyên tử (`RejectIfExists` cho báo cáo ca YC3; `Replace` cho snapshot MC2). Không chứa quy tắc nghiệp vụ. |
| **`FileStorage`** | Infrastructure | Cài đặt `final` của `IStorage`: `events.log` append bằng `std::ofstream` (RAII); `lot_state.dat` ghi qua `AtomicFileWriter(..., Replace)`; không để lại `.tmp`. | Cung cấp dịch vụ đọc/ghi tệp thật. Không lọc dữ liệu sai quy tắc nghiệp vụ khi nạp. |
| **`ConsoleReportExporter` / `TextFileExporter` / `CsvReportExporter`** | Infrastructure | Các lớp `final` cài `IReportExporter`; exporter tệp dùng `AtomicFileWriter(..., RejectIfExists)` để cấm ghi đè báo cáo ca cũ. | Định dạng `ShiftReportData` sang màn hình / `.txt` / `.csv`. Không giữ trạng thái ca. |

---

## 2. Phân tích P3 (Sở hữu & Vòng đời), P4 (Quan hệ) & P5 (Biến thiên & Phụ thuộc)

### P3 — Vòng đời & Sở hữu (MC2)
- **Trong `main.cpp` (Composition Root duy nhất)**: hạ tầng thật (`SystemClock`, `FileStorage`, `ConsoleNotifier`) được tạo **trước** `ParkingLot`, và `ConsoleUI` được tạo **sau** `ParkingLot`. Do C++ hủy ngược thứ tự trên stack (LIFO): `ConsoleUI` → `ParkingLot` → hạ tầng, không bao giờ tồn tại tham chiếu treo.
- **Trong `ParkingLot`**: thành viên giá trị được khai báo đúng thứ tự `passes_` → `cards_` → `zones_` → `sessions_` → `holds_` → `ledger_` → `monitor_` → `scanner_` → `reports_`. Nhờ vậy `reports_` (`ShiftReportGenerator` giữ `const SessionRegistry&` và `const CashLedger&`) luôn bị hủy **trước** `sessions_` và `ledger_`.
- **Rule of Zero & Ngoại lệ**: mọi lớp Domain (`CashEntry`, `CashLedger`, `ShiftReportData`, `ShiftReportGenerator`) và `FileStorage` đều tuân thủ **Rule of Zero** (không tự viết destructor). Duy nhất **`AtomicFileWriter`** tự viết `~AtomicFileWriter() noexcept` và xóa copy/move vì trực tiếp nắm giữ tài nguyên ngoài bộ nhớ (`std::FILE*` + tệp tạm `.tmp`).
- **Strong Guarantee khi nạp (`ParkingLot::loadFromStorage()`)**: dựng toàn bộ bản sao tạm cục bộ (`restoredSessions`, `restoredLedger`...), kiểm tra toàn bộ bất biến rồi mới `std::move` vào các sổ tại chỗ (giữ nguyên địa chỉ vùng nhớ của sổ nên hai `const&` trong `reports_` không bao giờ bị vô hiệu hóa).

### P4 — Quan hệ giữa các lớp
- **Composition (có-một, cùng vòng đời)**: `ParkingLot` sở hữu giá trị `CashLedger` và `ShiftReportGenerator`; `CashLedger` sở hữu `std::vector<CashEntry>`.
- **Association / Observation (chỉ quan sát)**: `ShiftReportGenerator` quan sát `const SessionRegistry&` và `const CashLedger&`; `ParkingLot` quan sát `IClock&`, `IStorage&`, `INotifier&`.
- **Interface implementation (là-một thuần hành vi)**: `FileStorage` & `InMemoryStorage` kế thừa `IStorage`; `ConsoleReportExporter`, `TextFileExporter`, `CsvReportExporter`, `MemoryReportExporter`, `FailingReportExporter` kế thừa `IReportExporter`. Cây kế thừa sâu đúng **1 tầng**, mọi lớp con đánh dấu `final` và `override`.

### P5 — Biến thiên & Phụ thuộc
- **Điểm biến thiên**: (1) Định dạng xuất báo cáo (`.txt`, `.csv`, console, tương lai có thể thêm JSON/PDF); (2) Hạ tầng lưu trữ (tệp thật trên đĩa vs bộ nhớ RAM khi kiểm thử).
- **Phần đứng yên**: `ShiftReportGenerator`, `CashLedger`, `ParkingLot` chỉ phụ thuộc `IReportExporter` và `IStorage` (không cần sửa 1 dòng Domain khi thêm định dạng mới hoặc thay Fake).

---

## 3. Quyết định cạnh tranh D — Tổng hợp báo cáo ca trực tiếp từ sổ hay dùng bộ đếm sự kiện (`ShiftCounters`)?

### Phác thảo hai phương án thực sự khả thi

**Phương án 1 (Được chọn) — Đọc trực tiếp từ sổ qua `const&` (Single Source of Truth):**
```cpp
class ShiftReportGenerator {
    const SessionRegistry& sessions_;  // chỉ đọc, không sở hữu
    const CashLedger& ledger_;         // chỉ đọc, không sở hữu
    DateTime currentShiftStart_;
public:
    ShiftReportData build(ReportMode mode, const DateTime& at) const;
};
```
Mỗi khi `Preview` hoặc `CloseShift`, `build()` duyệt `sessions_.allSessions()` và `ledger_.entriesIn(start, at)` theo nửa khoảng `[start, at)` để tính chính xác tồn đầu ca, vào/ra trong ca, tồn cuối ca theo phân khu và doanh thu cổng/quản lý.

**Phương án 2 (Bị loại) — Duy trì bộ đếm cộng dồn `ShiftCounters` theo từng sự kiện:**
```cpp
class ShiftCounters {
    int carriedOver_, entries_, exits_;
    Money gateRevenue_, managementRevenue_;
public:
    void onEnter(ZoneType z);
    void onExit(ZoneType z, ExitReason r);
    void onCash(bool atGate, Money amount);
    void resetForNextShift(int remaining);
};
```
Mỗi thao tác trong `ParkingLot` (`enterVehicle`, `confirmExit`, `recordGateCash`, `recordPassCash`, `loadFromStorage`) phải gọi thêm `counters_.onXxx(...)` để cập nhật đồng bộ.

### So sánh theo 7 tiêu chí đánh giá thiết kế (Mục 6.1)

| Tiêu chí | PA1: Đọc trực tiếp `const&` (Chọn) | PA2: Bộ đếm `ShiftCounters` (Loại) |
| :--- | :--- | :--- |
| **1. Responsibility** | Tách rõ: sổ lưu sự thật, `ShiftReportGenerator` chỉ tính tổng hợp. | Trách nhiệm bị rải: `ParkingLot` phải nhớ cập nhật bộ đếm ở mọi thao tác ghi. |
| **2. Cohesion** | Cao: mọi logic thống kê ca nằm tập trung trong 1 hàm `build()`. | Trung bình: trạng thái thống kê bị nhân đôi giữa sổ gốc và bộ đếm. |
| **3. Coupling** | Chỉ phụ thuộc 2 giao diện đọc `const` của sổ. | Coupling cao hơn: thêm 1 đường ghi mới trong `ParkingLot` dễ quên cập nhật `ShiftCounters`. |
| **4. Substitutability** | Kết quả luôn nhất quán tuyệt đối sau `loadFromStorage()` hay khôi phục sự cố. | Phải lưu thêm trường `ShiftCounters` trong snapshot; dễ lệch với sổ nếu tệp cũ hoặc lỗi rollback. |
| **5. Extensibility** | Thêm chỉ số thống kê mới (vd: đếm theo loại xe) chỉ sửa `build()`, không chạm luồng cổng. | Phải sửa thêm trường trong `ShiftCounters`, snapshot và mọi hàm gọi `onXxx`. |
| **6. Complexity** | Mã nguồn gọn, dễ kiểm chứng bất biến cân bằng lưu lượng. | Tăng độ phức tạp đồng bộ trạng thái & rollback khi Strong Guarantee kích hoạt. |
| **7. Lifetime safety** | Cần khóa thứ tự khai báo `reports_` sau `sessions_` và `ledger_` (đã kiểm chứng bằng Lifetime Log + ASan). | Không giữ tham chiếu sang sổ nên không lo thứ tự hủy, nhưng rủi ro sai lệch dữ liệu cao hơn. |

### Đánh đổi đã chấp nhận & Điều kiện lựa chọn không còn đúng nữa
- **Đánh đổi (Trade-off)**: Mỗi lần dựng báo cáo tốn thời gian tuyến tính $O(|S| + |C|)$ (duyệt toàn bộ lượt gửi và bút toán hiện có trong bộ nhớ) thay vì $O(1)$ như bộ đếm, đồng thời buộc `ParkingLot` giữ chặt thứ tự khai báo thành viên để không có tham chiếu treo. Với quy mô bãi xe trường học (vài trăm đến vài nghìn lượt/ngày), chi phí duyệt RAM chỉ dưới 1 ms nên hoàn toàn chấp nhận được.
- **Điều kiện khiến lựa chọn không còn đúng nữa**: Nếu hệ thống mở rộng thành bãi xe thương mại lưu giữ hàng trăm nghìn đến hàng triệu lượt gửi dài hạn trong bộ nhớ hoặc yêu cầu dashboard cập nhật theo từng mili-giây, việc quét toàn bộ sổ mỗi lần xem sẽ thành nút thắt hiệu năng — khi đó cần chuyển sang mô hình lưu trữ phân vùng theo ngày, chỉ mục thời gian, hoặc cơ chế đọc/ghi có cache cộng dồn được kiểm tra đối soát định kỳ.
