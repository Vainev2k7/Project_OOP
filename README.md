<<<<<<< HEAD
# Hệ thống Quản lý Bãi xe – Phần YC3 & MC2 (OOPR230279)

Tài liệu này mô tả cấu trúc mã nguồn, cách biên dịch/kiểm thử, **lý do lựa chọn từng kỹ thuật thiết kế**, và **mức độ đáp ứng các yêu cầu bắt buộc của Hồ sơ Thiết kế D3** cho cụm **YC3 (Báo cáo ca & Xuất tệp an toàn)** và **MC2 (Vòng đời, sở hữu, RAII & Lưu trữ bền vững)**.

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
│   ├── IReportExporter.h       # Interface cô lập định dạng xuất báo cáo (YC3)
│   ├── IStorage.h              # Interface thuần lưu sự kiện & bản chụp (MC2)
│   └── ShiftReportGenerator.h  # Dịch vụ tổng hợp số liệu ca nối tiếp [start, end)
├── infrastructure/             # [Tầng Infrastructure] Quản lý tài nguyên & I/O thật
│   ├── AtomicFileWriter.h      # Lớp RAII ghi tệp tạm, chống mất/ghi đè dữ liệu
│   ├── FileStorage.h           # Cài đặt IStorage ghi events.log & lot.dat (MC2)
│   └── ReportExporters.h       # 3 exporter thật (Console, .txt, .csv) + 2 fake test
└── tests/
    ├── fakes/
    │   └── InMemoryStorage.h   # Fake IStorage trên RAM có tiêm lỗi (failNextWrite)
    ├── test_yc3.cpp            # Bộ unit test tự động cho YC3 & AtomicFileWriter
    └── test_mc2.cpp            # Bộ unit test tự động cho IStorage, FileStorage & fake
```

> **Lưu ý khi ghép vào repo chung của nhóm (`src/domain/`, `src/infrastructure/`, `tests/fakes/`):**
> * Thay 3 tệp stub tạm (`Money.h`, `DateTime.h`, `SessionRegistry.h`) bằng bản chính thức của thành viên phụ trách (đặc biệt để bỏ `#include <cstdio>` khỏi `domain/DateTime.h`).
> * Tách 2 lớp fake (`MemoryReportExporter`, `FailingReportExporter`) từ `infrastructure/ReportExporters.h` sang `tests/fakes/FakeReportExporters.h` để tầng chạy thật không lẫn mã giả lập.
> * Cập nhật lại đường dẫn `#include` trong `tests/` khi chuyển vào bố cục có thư mục `src/`.
> * Bổ sung tệp `.gitignore` (bỏ qua `*.exe`, `*.o`, `build/`, `.vscode/`, `data/*.log`, `data/*.dat`).

---

## 2. Cách biên dịch và chạy kiểm thử (D4 & D5)

Mở terminal tại thư mục gốc của dự án:

### A. Trên WSL (Ubuntu), Linux hoặc macOS (khuyến nghị để chạy Sanitizer cho D5)

```bash
# Chạy bộ test YC3
g++ -std=c++17 -Wall -Wextra -g -fsanitize=address,undefined tests/test_yc3.cpp -o test_yc3 && ./test_yc3

# Chạy bộ test MC2 (Storage & Fake)
g++ -std=c++17 -Wall -Wextra -g -fsanitize=address,undefined tests/test_mc2.cpp -o test_mc2 && ./test_mc2
```

### B. Trên Windows (MinGW / PowerShell)

```powershell
# Chạy bộ test YC3
g++ -std=c++17 -Wall -Wextra tests/test_yc3.cpp -o test_yc3.exe
.\test_yc3.exe

# Chạy bộ test MC2 (Storage & Fake)
g++ -std=c++17 -Wall -Wextra tests/test_mc2.cpp -o test_mc2.exe
.\test_mc2.exe
```

**Kết quả mong đợi:** Không có cảnh báo biên dịch, không có lỗi bộ nhớ/UB từ sanitizer, và in ra lần lượt:

```text
All YC3 tests passed!
All MC2 storage tests passed!
=======
# Project_OOP_Group_12

## School Parking Lot — Đồ án OOPR230279

Hệ thống quản lý bãi đỗ xe trường học viết bằng **C++17** theo kiến trúc **3 tầng** (`domain`, `infrastructure`, `presentation`), kèm phần dịch có giới hạn sang **C# (.NET 8)**. Dự án đáp ứng đầy đủ 3 yêu cầu bắt buộc chung (**MC1–MC3**), 4 yêu cầu tự lựa chọn (**YC1–YC4**), 4 quyết định thiết kế cạnh tranh (**A–D**), kiểm thử tự động với fake viết tay và bằng chứng an toàn vòng đời (Sanitizer, Lifetime Log).

---

## 1. Thành viên và phân công sở hữu chính

Mỗi thành viên sở hữu ít nhất 1 yêu cầu tự chọn, 1 quyết định cạnh tranh (P1–P5), cụm class Domain có bất biến không tầm thường, phần kiểm thử, phần dịch C#, critique/refactor (D6) và nhật ký AI cá nhân (D7).

| Thành viên | Yêu cầu & QĐ cạnh tranh | Tệp / Class sở hữu chính | Phần dịch C# (.NET 8) | Trạng thái |
| :--- | :--- | :--- | :--- | :--- |
| **Trần Nguyên Phong** | **YC3** (Báo cáo bàn giao ca đa định dạng), **MC2** (RAII, lưu trữ tệp, build & `main.cpp`) — **QĐ D** | `CashEntry`, `CashLedger`, `ShiftReportData`, `ShiftReportGenerator`, `IReportExporter`, `IStorage`, `IoError.h`, `AtomicFileWriter`, `FileStorage`, `ReportFormat`, `ConsoleReportExporter`, `TextFileExporter`, `CsvReportExporter`, `InMemoryStorage`, `MemoryReportExporter`, `FailingReportExporter`, `TestHarness`, `CMakeLists.txt`, `main.cpp` | Dựng project `Parking.Translation` & `Parking.Translation.Tests`, rà bảng so sánh ngữ nghĩa | Đang chuyển từ nhánh cá nhân & chờ ghép `ParkingLot` |
| **Trần Gia Huy** | **YC1** (Rà soát xe quá giờ đóng cổng), **MC3** (Đa hình cách tính phí) — **QĐ A** | `ParkingSession`, `SessionRegistry`, `IPricingPolicy`, `TicketPricingPolicy`, `MonthlyPassPricingPolicy`, `OvernightScanner` | `IPricingPolicy`, `TicketPricingPolicy` (+ `PricingContext`) | Đang chờ đẩy bản chính thức lên nhánh riêng |
| **Nguyễn Văn Thiện Quý** | **YC2** (Lệnh tạm giữ xuất bãi), **MC1** (Value object nền, đồng hồ & luồng cổng) — **QĐ B** | `Types.h`, `DomainError.h`, `Money`, `DateTime`, `LicensePlate`, `FeeSchedule` (`FeeScheduleSpec`), `ExitQuote`, `SecurityHold`, `HoldRegistry`, `IClock`, `SystemClock`, `FakeClock` | `Money`, `FeeSchedule` | Đang chờ đẩy bản chính thức lên nhánh riêng |
| **Trần Hoàng Pho** | **YC4** (Thông báo mức lấp đầy phân khu), **MC2** (Thẻ tháng, kho thẻ lượt, phân khu & lifetime log) — **QĐ C** | `Zone`, `TicketCardPool`, `MonthlyPass`, `MonthlyPassRegistry`, `OccupancyAlert`, `ZoneOccupancyMonitor`, `INotifier`, `ConsoleNotifier`, `RecordingNotifier`, `FailingNotifier`, `LifetimeTrace` | `Zone` | Đang chờ đẩy bản chính thức lên nhánh riêng |

### Thành phần dùng chung (`ParkingLot` & `ConsoleUI` — chia rõ theo phương thức)

`ParkingLot` chỉ đóng vai trò điều phối (ủy thác nghiệp vụ chi tiết cho các entity, sổ và policy — không làm God Object), còn `ConsoleUI` chỉ nhận lệnh và hiển thị:

- **Trần Nguyên Phong**:
  - `ParkingLot`: `persist`, `recordGateCash`, `recordPassCash`, `previewShiftReport`, `exportShiftReport`, `snapshot`, `lastSnapshotSaveFailed`, điều phối `loadFromStorage` (`CashRecord`, `LotSnapshotData`).
  - `ConsoleUI`: `handleShiftReport`.
- **Trần Gia Huy**:
  - `ParkingLot`: `makePricingPolicy` (điểm chọn policy duy nhất), `updateFeeSchedule`, `scanOvernight`, `currentFee`, `openSessions`, khôi phục lượt gửi (`SessionRecord`).
  - `ConsoleUI`: `handleOvernightScan`, `handleFeeUpdate`.
- **Nguyễn Văn Thiện Quý**:
  - `ParkingLot`: Khung lớp & constructor (đúng thứ tự khai báo thành viên), luồng cổng (`enterVehicle`, `quoteNormalExit`, `quoteExceptionExit`, `confirmExit`), tạm giữ (`placeHold`, `liftHold`, `activeHolds`, `HoldRecord`).
  - `ConsoleUI`: `handleEntry`, `handleNormalExit`, `handleExceptionExit`, `handleHolds`, `askPlate`.
- **Trần Hoàng Pho**:
  - `ParkingLot`: Thẻ tháng (`registerMonthlyPass`, `renewMonthlyPass`, `reportLostMonthlyPass`, `findPass`), phân khu & điều tiết (`setOverflowMotorbikeToCar`, `changeZoneCapacity`, `changeZoneThreshold`, `chooseZone`, `observeZone`, `zone`, `overflowEnabled`), khôi phục zone/kho thẻ/thẻ tháng (`ZoneRecord`, `TicketCardRecord`, `PassRecord`).
  - `ConsoleUI`: `showDashboard`, `handleMonthlyPass`, `handleZoneSettings`.

---

## 2. Kiến trúc 3 tầng & Cấu trúc thư mục

```text
parking-lot/
├─ CMakeLists.txt
├─ build.ps1                # Build + test bằng g++ (không cần CMake): .\build.ps1 [-Asan] [-Run]
├─ src/
│  ├─ domain/               # Thư viện tĩnh domain_core (thuần nghiệp vụ, không I/O)
│  │  ├─ common/            # Types.h, DomainError.h, LifetimeTrace.h
│  │  ├─ value/             # Money, DateTime, LicensePlate, FeeSchedule, ExitQuote, CashEntry, OccupancyAlert, ShiftReportData
│  │  ├─ entity/            # Zone, TicketCardPool, ParkingSession, SessionRegistry, MonthlyPass, MonthlyPassRegistry, SecurityHold, HoldRegistry, CashLedger
│  │  ├─ pricing/           # IPricingPolicy, TicketPricingPolicy, MonthlyPassPricingPolicy
│  │  ├─ service/           # OvernightScanner, ZoneOccupancyMonitor, ShiftReportGenerator
│  │  ├─ port/              # IClock, IStorage, INotifier, IReportExporter
│  │  └─ ParkingLot.h/.cpp
│  ├─ infrastructure/       # Thư viện tĩnh infra_real (cài đặt thật cho port, RAII tệp)
│  ├─ presentation/         # Presentation: ConsoleUI.h/.cpp
│  └─ main.cpp              # Điểm DUY NHẤT tạo hạ tầng thật và tiêm vào Domain
├─ tests/
│  ├─ fakes/                # FakeClock, InMemoryStorage, RecordingNotifier, FailingNotifier, MemoryReportExporter, FailingReportExporter
│  ├─ TestHarness.h/.cpp
│  └─ test_<tên>_<chủ đề>.cpp
├─ port_csharp/           # Parking.Translation (.NET 8) + Parking.Translation.Tests (xUnit)
└─ docs/                    # D3, lifetime log, debug_<tên>.md, meetings/, contribution_log.md, D6, D7
```

### Quy tắc phụ thuộc giữa các tầng (kiểm tra tự động bằng CMake)

| Target CMake | Tầng | Được phép `#include` | Quy tắc cấm bắt buộc |
| :--- | :--- | :--- | :--- |
| **`domain_core`** (static) | Domain Core (`src/domain/`) | Thư viện chuẩn thuần (`<string>`, `<vector>`, `<map>`, `<array>`, `<optional>`, `<memory>`, `<cstdint>`, `<stdexcept>`, `<algorithm>`...) và header nội bộ `domain/` | Cấm `<iostream>`, `<fstream>`, `<sstream>`, `<cstdio>`, `<ctime>`, `<chrono>`, `<filesystem>`, `<random>`, mọi tệp trong `infrastructure/`, `presentation/`, `tests/`. Không liên kết `infra_real`. |
| **`infra_real`** (static) | Infrastructure (`src/infrastructure/`) | Header `domain/` (để cài đặt port) + thư viện chuẩn I/O | Cấm `presentation/`; không tự kiểm tra quy tắc nghiệp vụ, không tự lọc bản ghi sai khi nạp, không chứa class Fake. |
| **`parking_app`** | Presentation (`src/presentation/` + `main.cpp`) | Header `domain/` (`ParkingLot.h`, value objects), `<iostream>` | `ConsoleUI` không tự tính tiền, không kiểm tra đầy chỗ/đóng cổng/tạm giữ; `main.cpp` chỉ nối tầng và gọi `ui.run()`. |
| **`parking_tests`** | Kiểm thử (`tests/`) | `domain_core` + `tests/fakes/` (chỉ test #8 và #13 liên kết thêm `infra_real` cho tệp thật & RAII) | Không dùng đồng hồ thật; mọi fake trong `tests/fakes/` đều phải được ít nhất 1 ca test dùng thật. |

---

## 3. Quy ước kỹ thuật C++17 & Nghiệp vụ cốt lõi đã chốt

### 3.1. Cơ chế OOP bắt buộc & Quy ước mã nguồn
- **Cam kết viết thành văn**: Mọi class quan trọng có khối `// CAM KẾT:` ngay đầu class trong `.h`, thiết lập ở constructor (dùng `explicit` với constructor 1 tham số) và có ít nhất 3 nhóm test (hợp lệ, biên, cố tình vi phạm).
- **Include guard & Header**: Luôn dùng include guard truyền thống `#ifndef PARKING_<TẦNG>_<TÊNTỆP>_H` … `#define` … `#endif` (không dùng `#pragma once`, không `using namespace` trong `.h`). Thứ tự `#include`: header của chính `.cpp` → header dự án → thư viện chuẩn.
- **Namespace & Đặt tên**: `parking` (domain), `parking::infra` (infra), `parking::ui` (ui), `parking::fake` (fakes). Class/struct/enum `PascalCase`; interface tiền tố `I`; hàm `camelCase`; trường private `camelCase_`; hằng nội bộ `kPascalCase`; lỗi và chú thích dùng tiếng Việt UTF-8.
- **Sở hữu, RAII & Rule of Zero**:
  - Sở hữu bằng `std::unique_ptr<T>` hoặc thành viên giá trị; `const T&` / `const T*` chỉ để quan sát; liên kết chéo giữa các sổ chỉ dùng `SessionId`.
  - Entity xóa copy (`= delete`); Value Object bất biến, theo Rule of Zero, có `operator==` và `operator!=`.
  - Chỉ có **2 ngoại lệ có lý do của Rule of Zero**: `AtomicFileWriter` (RAII `std::FILE*` + tệp tạm) và `LifetimeTag` (ghi nhận vòng đời tạo/hủy cho lifetime log MC2).
  - Thứ tự khai báo thành viên trong `ParkingLot` và khởi tạo trong `main.cpp` đảm bảo bên quan sát luôn bị hủy trước đối tượng bị quan sát.
- **Đa hình**: Interface thuần có `virtual ~IX() = default;`, lớp cài đặt dùng `final` và `override`.
- **Xử lý lỗi & Bảo đảm mạnh (Strong Guarantee)**: Vi phạm nghiệp vụ ném `parking::DomainError`; lỗi I/O ném `parking::infra::IoError`. Thao tác ghi kiểm tra đủ trước khi thay đổi bộ nhớ; lỗi từ `INotifier` bị bắt trong `ZoneOccupancyMonitor::observe` để không chặn luồng vào/ra xe; `ConsoleUI` là nơi duy nhất bắt và in lỗi.
- **Danh sách CẤM (tránh lỗi bị trừ điểm)**: Không dùng setter phản xạ phá cam kết, không `new`/`delete` sở hữu trần, không `std::shared_ptr`, không `dynamic_cast`, không `switch`/`if` theo `CardKind` ngoài `ParkingLot::makePricingPolicy`, không đưa quy tắc nghiệp vụ ra `ConsoleUI` hoặc `FileStorage`.

### 3.2. Tóm tắt quy tắc nghiệp vụ & Lưu tệp thống nhất
- **Biểu phí mặc định**: Thẻ lượt: Xe đạp `1.000đ`, Xe máy `4.000đ`, Ô tô `20.000đ`. Thẻ tháng (chỉ xe máy): `50.000đ / 30 ngày`. Phí qua đêm: `50.000đ / đêm` (mọi xe & mọi loại thẻ). Phạt mất thẻ: `50.000đ` (thẻ tháng thêm `20.000đ` cấp lại). Không tạo `CashEntry` cho khoản `0đ`.
- **Giờ đóng cổng & Đếm đêm**: Nhận xe khi `secondOfDay <= 79200` (`22:00:00`), từ `22:00:01` từ chối. Số đêm = số mốc `22:00:00` thỏa `entry <= M < exit` (vào `21:55` ra `22:00:00` → `0` đêm; ra `22:00:01` → `1` đêm).
- **Cổng ra 2 bước & Điều tiết**: Báo giá (`quoteNormalExit` / `quoteExceptionExit`) → `confirmExit` tính lại tại `now`, nếu khác báo giá cũ (qua mốc `22:00`, có lệnh tạm giữ, lượt đã đóng) thì từ chối. Khu xe máy đầy + bật điều tiết + khu ô tô còn chỗ → xe máy đỗ khu ô tô (trả chỗ khu ô tô, tính giá xe máy).
- **Lưu trữ văn bản (RAII)**:
  - `data/lot_state.dat`: Snapshot UTF-8 phân tách `|` (thoát `|` → `\|`, `\` → `\\`), ghi bằng `AtomicFileWriter(..., OverwriteMode::Replace)`.
  - `data/events.log`: Nhật ký sự kiện chế độ append, đóng theo RAII.
  - Báo cáo ca `.txt` / `.csv`: Ghi bằng `AtomicFileWriter(..., OverwriteMode::RejectIfExists)` để không ghi đè tệp có sẵn.

---

## 4. Phần dịch có giới hạn sang C# (.NET 8)

Đặt tại `port_csharp/` (`Parking.Translation` và `Parking.Translation.Tests` với xUnit, bật `<Nullable>enable</Nullable>`), dịch **4 thành phần cốt lõi** giữ nguyên hợp đồng/bất biến:
1. `Money` (`readonly struct`, `IEquatable<Money>`, `IComparable<Money>`, cộng có `checked`) — Quý.
2. `FeeSchedule` (`sealed class`, `IEquatable<FeeSchedule>`, chặn `with`) — Quý.
3. `Zone` (`sealed class`, `private set`, so sánh theo định danh thực thể) — Pho.
4. `IPricingPolicy` + `TicketPricingPolicy` (+ `PricingContext`) — Huy.

Bảng so sánh khác biệt ngữ nghĩa giữa C++17 và C# (equality, value/reference semantics, sở hữu/GC, kiểm soát truy cập) được trình bày trong `docs/` (D3) và kiểm chứng bằng bộ test đối chiếu cùng dữ liệu đầu vào.

---

## 5. Quy ước làm việc trên Git & Sử dụng AI (D4–D7)

1. **Nhánh làm việc**: Không push trực tiếp lên `main` (`main` luôn biên dịch sạch và test xanh). Mỗi thành viên làm việc trên nhánh riêng theo quy ước `<tên>/<việc>` (ví dụ: `phong/storage-report`, `huy/pricing-session`, `quy/value-objects`, `pho/zone-monitor` — hoặc theo đầu việc `feature/yc1-mc3`, `feature/yc2-mc1`, `feature/yc3-mc2`, `feature/yc4`).
2. **Truy vết đóng góp cá nhân**: Kiểm tra đúng `user.name` và `user.email` của chính mình trước khi commit. Commit message theo mẫu `[Tên] <Class/Thành phần>: <mô tả ngắn>` (ví dụ: `[Huy] ParkingSession: kiểm tra giờ vào trước giờ đóng cổng`).
3. **Pull Request & Review**: Gộp mã vào `main` qua Pull Request, hoàn thành checklist trong `.github/pull_request_template.md`, có ít nhất 1 thành viên duyệt và bộ test + Sanitizer chạy xanh.
4. **Sửa tệp thành viên khác & Đổi chữ ký header**: Mọi chỉnh sửa trên tệp của bạn khác phải qua PR có người sở hữu duyệt; nếu cần thay đổi chữ ký `.h` đã thống nhất, phải mở issue chốt cả nhóm và cập nhật đồng thời hồ sơ D3 để sơ đồ khớp 1–1 với mã nguồn.
5. **Trách nhiệm giải trình khi dùng AI**: Mỗi thành viên duy trì nhật ký sử dụng AI cá nhân (D7) và nhóm thực hiện tối thiểu 1 bản **AI-audit** (kiểm tra lỗi bất biến, sở hữu, dispatch, sai lệch ngữ nghĩa bản dịch). Mọi thành viên phải tự giải thích, trace và chỉnh sửa được mã nguồn đứng tên mình khi bảo vệ không có AI.

---

## 6. Biên dịch, Kiểm thử tự động & Bằng chứng an toàn

> **Lưu ý**: Đặt thư mục clone ở đường dẫn **không dấu, không khoảng trắng** để tránh lỗi đường dẫn `std::filesystem` trên Windows.

### 6.1. Biên dịch & chạy toàn bộ dự án (CMake)
Cờ biên dịch bắt buộc cho mọi target: `-std=c++17 -Wall -Wextra -Wpedantic` (biên dịch sạch không cảnh báo).

```powershell
# Cấu hình và biên dịch
cmake -S . -B build
cmake --build build

# Chạy toàn bộ bộ kiểm thử tự động (15 ca biên D3 + unit tests)
.\build\parking_tests.exe

# Chạy ứng dụng console
.\build\parking_app.exe
```

### 6.2. Chạy kiểm thử với Sanitizer (bắt buộc trước khi merge vào `main`)
Xác nhận không rò rỉ bộ nhớ, không use-after-free, không double-free dưới `-fsanitize=address,undefined`:

```bash
cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build-debug
./build-debug/parking_tests
```

### 6.3. Biên dịch nhanh một tệp kiểm thử đơn lẻ (Windows — MinGW / PowerShell)
```powershell
# Ví dụ chạy kiểm thử lưu trữ / RAII (MC2)
g++ -std=c++17 -Wall -Wextra -Wpedantic -Isrc tests/test_phong_storage.cpp src/infrastructure/AtomicFileWriter.cpp src/infrastructure/FileStorage.cpp -o test_mc2.exe
.\test_mc2.exe
```

### 6.4. Quy ước kiểm thử & Bằng chứng MC2
- **Harness dùng chung**: `tests/TestHarness.h` (`CHECK`, `CHECK_EQ`, `CHECK_THROWS`, `CHECK_NOTHROW`), mã thoát khác `0` nếu có ca trượt.
- **Mốc thời gian cố định**: Mọi test dùng `FakeClock` với ngày cố định `2026-12-16`; các test có ghi đĩa thật (#8, #13) chỉ ghi vào thư mục tạm `tests/tmp/` và tự dọn sạch.
- **Fake được dùng thật**: `FakeClock` (#3, #4, #6, #7, #9–#13, #15), `InMemoryStorage` (#5, #8), `RecordingNotifier` & `FailingNotifier` (#14), `MemoryReportExporter` & `FailingReportExporter` (#13).
- **Lifetime Log (MC2)**: Kịch bản mất thẻ tháng `MP-0001` (test #7) xuất nhật ký `[CREATE]` / `[LOCK]` / `[DESTROY]` qua `LifetimeTrace` để đối chiếu thứ tự hủy với Ownership Map trong D3/D5.

### 6.5. Chạy kiểm thử phần dịch C# (.NET 8)
```powershell
dotnet test port_csharp/Parking.Translation.Tests
>>>>>>> group/main
```

---

<<<<<<< HEAD
## 3. Giải thích vì sao chọn các kỹ thuật hiện tại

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

## 4. Đối chiếu các yêu cầu bắt buộc của D3

Bảng dưới đây kiểm chứng cách cụm **YC3 + MC2** đáp ứng đúng bộ yêu cầu của **Hồ sơ Thiết kế D3** (theo đề cương OOPR230279):

| Yêu cầu của D3 | Cách đáp ứng trong cụm YC3 & MC2 |
| :--- | :--- |
| **P1 – Cam kết (Invariants)** | Mọi class quan trọng đều ghi rõ cam kết ở đầu tệp `.h` và kiểm tra trong constructor/thao tác: `CashEntry` (`entryId > 0`, `amount > 0`, khoản thẻ tháng `collectedAtGate == false`); `CashLedger` (chỉ thêm, `entryId` tăng dần); `ShiftReportData` (`carriedOver + entries - exits == remainingTotal == Σ remainingByZone`, `gateRevenue <= totalRevenue`); `ShiftReportGenerator` (ca nối tiếp `[start, end)`, `Preview` không đổi mốc ca); `IStorage`/`FileStorage` (bản ghi sự kiện 1 dòng logic không rỗng, không chứa `\n`/`\r`, không để lại `.tmp`). |
| **P2 – Trách nhiệm & Cohesion** | `ShiftReportGenerator` chỉ tổng hợp số liệu; việc định dạng và ghi tệp ủy thác hoàn toàn cho `IReportExporter`; `AtomicFileWriter` chỉ đảm nhận ghi tệp nguyên tử; `FileStorage` chỉ đọc/ghi `events.log` và `lot.dat`. Không có logic nghiệp vụ nào rò rỉ ra tầng Infrastructure hay Presentation. |
| **P3 – Sở hữu & Vòng đời** | `ParkingLot` sở hữu giá trị `SessionRegistry`, `CashLedger`, `ShiftReportGenerator` (khai báo `reports_` **sau** hai sổ để đảm bảo hủy trước, không tham chiếu treo). `AtomicFileWriter` và các stream trong `FileStorage` là biến cục bộ trên stack, tự giải phóng qua RAII khi thoát scope hoặc ném ngoại lệ. |
| **P4 – Phụ thuộc & Tách tầng** | Domain Core (`CashEntry`, `CashLedger`, `ShiftReportData`, `ShiftReportGenerator`, `IReportExporter`, `IStorage`) chỉ phụ thuộc lẫn nhau và thư viện chuẩn phi-I/O. I/O thật nằm gọn ở `infrastructure/`, bản fake nằm ở `tests/fakes/`. |
| **P5 – Khả năng kiểm thử & Fake** | Tách `IReportExporter` và `IStorage` giúp kiểm thử toàn bộ ca hợp lệ, ca biên giao ca `12:00:00`, ca vi phạm dữ liệu và kịch bản lỗi ghi đĩa mà không cần chạm ổ cứng thật (dùng `FailingReportExporter` và `InMemoryStorage` với cờ `failNextWrite`). |
=======
## 7. Tài liệu & Sản phẩm bàn giao (`docs/`)

- **D3**: Hồ sơ thiết kế & biện minh (CRC, class diagram, ownership map, P1–P5, 4 quyết định cạnh tranh, bảng so sánh ngữ nghĩa C#).
- **D5**: Kết quả chạy bộ test, log Sanitizer, bản chạy thật Lifetime Log (kịch bản `MP-0001`), nhật ký debug cá nhân (`docs/debug_<tên>.md`).
- **D6**: Nhận xét kỹ thuật chéo (`critique`), refactor đã kiểm chứng và báo cáo tác động Yêu cầu thay đổi Tuần 11.
- **D7 & Quản trị nhóm**: Nhật ký sử dụng AI cá nhân + AI-audit nhóm, biên bản họp (`docs/meetings/`), và `docs/contribution_log.md`.
>>>>>>> group/main
