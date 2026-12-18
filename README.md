# Project_OOP_Group_12
# School Parking Lot — Đồ án OOPR230279

Hệ thống quản lý bãi đỗ xe trường học viết bằng **C++17** theo kiến trúc 3 tầng (`domain`, `infrastructure`, `presentation`), tập trung vào bất biến nghiệp vụ, quản lý vòng đời tài nguyên bằng RAII, đa hình qua interface thuần và kiểm thử tự động với fake.

## Thành viên và phân công sở hữu chính

| Thành viên | Phần phụ trách | Tệp / Class sở hữu chính | Trạng thái |
| :--- | :--- | :--- | :--- |
| **Trần Nguyên Phong**| YC3 (Báo cáo ca), MC2 (Lưu trữ an toàn) | `CashEntry.h`, `CashLedger.h`, `ShiftReportData.h`, `ShiftReportGenerator.h`, `IReportExporter.h`, `IStorage.h`, `AtomicFileWriter.h`, `ReportExporters.h`, `FileStorage.h`, `InMemoryStorage.h`, `FakeReportExporters.h`, `test_yc3.cpp`, `test_mc2.cpp` | Đang chuyển từ nhánh cá nhân & chờ ghép `ParkingLot` |
| **Trần Gia Huy** | YC1, MC3, lõi thời gian/tiền/phiên gửi | `DateTime.h`, `Money.h`, `ParkingSession.h`, `SessionRegistry.h` | Đang chờ đẩy bản chính thức lên nhánh riêng |
| **Nguyễn Quý** | YC2, MC1, điều phối & UI | `ParkingLot.h`, `ConsoleUI.h` | Đang chờ đẩy bản chính thức lên nhánh riêng |
| **Trần Hoàng Pho** | YC4, thông báo, thẻ tháng, khu vực | `INotifier.h`, `MonthlyPass.h`, `Zone.h` | Đang chờ đẩy bản chính thức lên nhánh riêng |

## Kiến trúc 3 tầng

- **`src/domain/`**: Chứa logic nghiệp vụ, bất biến và interface thuần (`IStorage`, `IReportExporter`, `INotifier`). Không phụ thuộc I/O hay hệ thống tệp, có thể biên dịch và kiểm thử độc lập bằng fake.
- **`src/infrastructure/`**: Cài đặt thật cho các interface tầng Domain (`FileStorage`, `AtomicFileWriter`, `ReportExporters`). Không chứa quyết định nghiệp vụ hay class Fake của kiểm thử.
- **`src/presentation/`**: Giao diện `ConsoleUI` và điểm khởi tạo dependency tại `main.cpp`.
- **`tests/fakes/`**: Chứa các bản giả lập viết tay (`InMemoryStorage`, `FakeReportExporters`) phục vụ kiểm thử đơn vị và tiêm lỗi.
- **`port_csharp/`**: Phần dịch có giới hạn (2–4 class) sang C# giữ nguyên hợp đồng/bất biến cho D4.

## Quy ước làm việc trên Git (D4)

1. Không `push` trực tiếp lên `main`. Mỗi thành viên tạo nhánh riêng theo đầu việc (ví dụ: `feature/yc3-mc2`, `feature/yc1-mc3`, `feature/yc2-mc1`, `feature/yc4`).
2. Trước khi commit, mỗi thành viên kiểm tra đúng `user.name` và `user.email` của chính mình để lịch sử Git truy vết đúng đóng góp cá nhân.
3. Gộp mã vào `main` qua **Pull Request** và hoàn thành checklist trong `.github/pull_request_template.md`.
4. Luôn dùng include guard truyền thống `#ifndef ... #define ... #endif` trong tệp `.h`.

## Biên dịch và chạy kiểm thử

Đặt thư mục clone ở đường dẫn không dấu, không khoảng trắng để tránh lỗi đường dẫn `std::filesystem` trên Windows.

**Kiểm thử MC2 (lưu trữ):**
- Windows (MinGW / PowerShell):
  ```powershell
  g++ -std=c++17 -Wall -Wextra tests/test_mc2.cpp -o test_mc2.exe
  .\test_mc2.exe
