# Project_OOP_Group_12

## School Parking Lot — Đồ án OOPR230279

Hệ thống quản lý bãi đỗ xe trường học viết bằng **C++17** theo kiến trúc 3 tầng (`domain`, `infra`, `ui`), kết hợp phần dịch có giới hạn sang **C# (.NET 8)**. Dự án tập trung vào bảo toàn bất biến nghiệp vụ (MC1), quản lý vòng đời và tài nguyên ngoài bộ nhớ bằng RAII & sở hữu tường minh (MC2), đa hình qua interface thuần (MC3), và kiểm thử tự động bằng fake viết tay.

---

## Thành viên và phân công sở hữu chính

| Thành viên | Phần phụ trách chính | Tệp / Class sở hữu chính | Phần dịch C# (.NET 8) | Trạng thái |
| :--- | :--- | :--- | :--- | :--- |
| **Trần Gia Huy** | **YC1** (Rà soát xe quá giờ đóng cổng), **MC3** (Đa hình cách tính phí — QĐ A) | `ParkingSession`, `SessionRegistry`, `IPricingPolicy`, `TicketPricingPolicy`, `MonthlyPassPricingPolicy`, `OvernightScanner` | `IPricingPolicy`, `TicketPricingPolicy`, `PricingContext` | Đang chờ đẩy bản chính thức lên nhánh riêng |
| **Nguyễn Văn Thiện Quý** | **YC2** (Lệnh tạm giữ xuất bãi), **MC1** (Value object nền & luồng cổng — QĐ B) | `Types.h`, `DomainError.h`, `Money`, `DateTime`, `LicensePlate`, `FeeSchedule` (`FeeScheduleSpec`), `ExitQuote`, `SecurityHold`, `HoldRegistry`, `IClock`, `SystemClock`, `FakeClock` | `Money`, `FeeSchedule` | Đang chờ đẩy bản chính thức lên nhánh riêng |
| **Trần Nguyên Phong** | **YC3** (Báo cáo bàn giao ca đa định dạng), **MC2** (RAII, lưu trữ tệp, build & `main.cpp` — QĐ D) | `CashEntry`, `CashLedger`, `ShiftReportData`, `ShiftReportGenerator`, `IReportExporter`, `IStorage`, `IoError.h`, `AtomicFileWriter`, `FileStorage`, `ReportFormat`, `ConsoleReportExporter`, `TextFileExporter`, `CsvReportExporter`, `InMemoryStorage`, `MemoryReportExporter`, `FailingReportExporter`, `TestHarness`, `CMakeLists.txt`, `main.cpp` | Dựng project `Parking.Translation` & test, rà bảng so sánh ngữ nghĩa | Đang chuyển từ nhánh cá nhân & chờ ghép `ParkingLot` |
| **Trần Hoàng Pho** | **YC4** (Thông báo mức lấp đầy phân khu), **MC2** (Thẻ tháng, kho thẻ lượt, khu vực & lifetime log — QĐ C) | `Zone`, `TicketCardPool`, `MonthlyPass`, `MonthlyPassRegistry`, `OccupancyAlert`, `ZoneOccupancyMonitor`, `INotifier`, `ConsoleNotifier`, `RecordingNotifier`, `FailingNotifier`, `LifetimeTrace` | `Zone` | Đang chờ đẩy bản chính thức lên nhánh riêng |

### Thành phần dùng chung (chia theo phương thức / menu)

`ParkingLot` (`src/domain/ParkingLot.h/.cpp`) và `ConsoleUI` (`src/ui/ConsoleUI.h/.cpp`) do cả 4 thành viên cùng đóng góp, phân chia rõ người sở hữu theo từng phương thức:

- **Trần Gia Huy**:
  - `ParkingLot`: `makePricingPolicy`, `updateFeeSchedule`, `scanOvernight`, `currentFee`, `openSessions`, khôi phục lượt gửi (`SessionRecord`).
  - `ConsoleUI`: `handleOvernightScan`, `handleFeeUpdate`.
- **Nguyễn Văn Thiện Quý**:
  - `ParkingLot`: Khung lớp & constructor, luồng cổng (`enterVehicle`, `quoteNormalExit`, `quoteExceptionExit`, `confirmExit`), lệnh tạm giữ (`placeHold`, `liftHold`, `activeHolds`, `HoldRecord`).
  - `ConsoleUI`: `handleEntry`, `handleNormalExit`, `handleExceptionExit`, `handleHolds`, `askPlate`.
- **Trần Nguyên Phong**:
  - `ParkingLot`: `persist`, `recordGateCash`, `recordPassCash`, `previewShiftReport`, `exportShiftReport`, `snapshot`, `lastSnapshotSaveFailed`, điều phối `loadFromStorage` (`CashRecord`, `LotSnapshotData`).
  - `ConsoleUI`: `handleShiftReport`.
- **Trần Hoàng Pho**:
  - `ParkingLot`: Thẻ tháng (`registerMonthlyPass`, `renewMonthlyPass`, `reportLostMonthlyPass`, `findPass`), phân khu & điều tiết (`setOverflowMotorbikeToCar`, `changeZoneCapacity`, `changeZoneThreshold`, `chooseZone`, `observeZone`, `zone`, `overflowEnabled`), khôi phục zone/kho thẻ/thẻ tháng (`ZoneRecord`, `TicketCardRecord`, `PassRecord`).
