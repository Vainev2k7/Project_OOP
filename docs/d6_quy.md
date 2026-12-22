# Hồ sơ Đánh giá & Refactor cá nhân (D6) — Nguyễn Văn Thiện Quý

---

## 1. Nhận xét kỹ thuật (Critique ≤ nửa trang) về thành phần của bạn cùng nhóm

- **Đối tượng nhận xét**: Cụm cảnh báo mức lấp đầy **YC4** của **Trần Hoàng Pho** (`src/domain/service/ZoneOccupancyMonitor.h/.cpp`, `src/domain/value/OccupancyAlert.h/.cpp`).
- **Điểm mạnh (theo P1, P5)**:
  - Cam kết viết thành văn rõ ràng: phát **đúng một** `OccupancyAlert` mỗi lần mức lấp đầy đổi, không báo lặp, lỗi kênh thông báo không làm hỏng luồng xe vào/ra. `OccupancyAlert` là value object bất biến, tự kiểm tra `prevLevel != newLevel` và `0 <= occupied <= capacity` (*cam kết* và *cohesion* tốt).
  - Kênh thông báo được tách sau `INotifier&` (chỉ quan sát, không sở hữu), có `RecordingNotifier`/`FailingNotifier` dùng thật trong `tests/test_pho_yc4.cpp`; `syncFrom` tránh báo giả sau khi nạp snapshot và được gọi đúng chỗ ở `ParkingLot.cpp:324` (*extensibility* và *testability* tốt).
- **Điểm cần cải thiện (theo P1, 7 tiêu chí)**:
  1. **`catch (...)` bắt rộng hơn cam kết (`ZoneOccupancyMonitor.cpp`, hàm `observe`)**: Dòng `notifier_.notify(OccupancyAlert(...))` dựng `OccupancyAlert` **bên trong** khối `try`. Cam kết chỉ hứa bắt *lỗi của INotifier*, nhưng nếu constructor `OccupancyAlert` ném `DomainError` thì lỗi nghiệp vụ đó cũng bị nuốt và đếm chung vào `notifyFailures_`. Hiện tại chưa xảy ra vì `Zone::requireValid` (`Zone.cpp:26–31`) đã giữ `0 <= occupied <= capacity`, nhưng nếu sau này `Zone` hoặc `OccupancyAlert` thêm ràng buộc mới thì lỗi domain sẽ bị che đi và test không phát hiện được.
  2. **Lỗi kênh thông báo "im lặng" khi chạy thật**: `notifyFailures()` chỉ được đọc trong test (`test_pho_yc4.cpp:112`); `ParkingLot` có mở ra qua `occupancyMonitor()` nhưng `ConsoleUI` không hiển thị. Nếu kênh thông báo hỏng, người trực bãi không biết cảnh báo đã bị mất.
- **Đề xuất & Đánh đổi**: Dựng `const OccupancyAlert alert(...)` **trước** khối `try`, chỉ bọc `notifier_.notify(alert)` trong `try/catch`, kèm 1 ca test chứng minh lỗi domain không bị nuốt; hiển thị `notifyFailures()` trên `showDashboard`. Đánh đổi gần như bằng 0 (đổi vị trí 1 dòng + 1 dòng hiển thị), đổi lại phạm vi bắt lỗi khớp đúng cam kết.

---

## 2. Refactor cá nhân đã kiểm chứng (trên phần sở hữu của Nguyễn Văn Thiện Quý)

### Vấn đề trước refactor (theo 7 tiêu chí)
Trong `src/domain/ParkingLot.cpp`, luồng cổng ra (phần Quý sở hữu theo README Mục 1) **lặp nguyên văn** điều kiện so khớp biển số ở hai phương thức `ParkingLot::quoteNormalExit` và `ParkingLot::quoteExceptionExit`:

```cpp
if (s.plate().has_value() && (trimCopy(plate).empty() || LicensePlate(plate) != *s.plate()))
    throw DomainError("Biển số không khớp với lượt gửi.");
```

Đây là **một quy tắc nghiệp vụ duy nhất** ("lượt có biển thì biển nhập vào phải khớp sau chuẩn hóa") nhưng nằm ở hai nơi, làm giảm **cohesion** và tăng rủi ro **bảo trì**. Đồng thời, D5 của Quý đã ghi một khoảng trống kiểm thử: chưa có ca test "lập lệnh tạm giữ cho lượt **đã đóng**" ở mức `ParkingLot`.

### Giải pháp sau refactor
1. Viết test **trước khi refactor** và chạy trên code cũ: tệp mới `tests/test_quy_lot.cpp` gồm 2 ca (9 check), đăng ký trong `tests/test_main.cpp`:
   - `quy_lot_tam_giu_luot_da_dong_bi_tu_choi`: lượt đã ra thì `placeHold` ném `DomainError`, **không** ghi thêm sự kiện vào `IStorage`, không có lệnh Active (lấp khoảng trống của D5).
   - `quy_lot_kiem_tra_bien_so_hai_loi_ra`: cả hai lối ra đều từ chối biển lệch và biển rỗng/toàn khoảng trắng, đều nhận biển viết thường có khoảng trắng hai đầu (`" 59x1-12345 "`).
2. Tách helper riêng tư `ParkingLot::requirePlateMatches(const ParkingSession&, const std::string&) const` trong `src/domain/ParkingLot.h/.cpp`, đặt cạnh `requireOpenSession` và `requireNotHeld` đã có, làm **nguồn sự thật duy nhất** cho quy tắc so khớp biển số. Hai lối ra chỉ còn 1 dòng gọi helper, **giữ nguyên 100% chữ ký công khai, thông báo lỗi và thứ tự kiểm tra** (`ExitReason::PlateTypo` vẫn đi nhánh riêng).

### Bằng chứng kiểm thử giữ nguyên hành vi
- **Trước refactor** (bản tích hợp `pho/ci-test`, commit `d603348`): CMake build 0 cảnh báo; `parking_tests` đạt **654 checks, 0 failures**. Sau khi thêm `test_quy_lot.cpp` trên **code cũ**: **663 checks, 0 failures** (+9 check mới đều đạt).
- **Sau refactor**: CMake build 0 cảnh báo; `parking_tests` đạt **663 checks, 0 failures** ở cả bản thường lẫn bản Debug ASan+UBSan (`ASAN_OPTIONS=detect_leaks=1`), không có báo cáo sanitizer.
- **Test thật sự bảo vệ helper**: cố ý sửa `requirePlateMatches` thành bỏ qua biển rỗng thì `parking_tests` báo **2 failures** (`test_quy_lot.cpp:53` và `:58`); trả code về thì xanh lại.

---

## 3. Khung sẵn cho Báo cáo tác động Yêu cầu thay đổi (Tuần 11)

*(Sẽ điền chi tiết ngay khi giảng viên công bố Yêu cầu thay đổi Tuần 11)*
- **Yêu cầu thay đổi nhận được**: `[Chờ đề Tuần 11]`
- **Các tệp/class PHẢI sửa & lý do**: `[...]`
- **Các tệp/class KHÔNG phải sửa & lý do kiến trúc (P5/tách tầng)**: `[...]`
- **Điểm yếu thiết kế lộ ra (nếu có) & hướng refactor**: `[...]`
