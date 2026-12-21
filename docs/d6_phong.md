# Hồ sơ Đánh giá & Refactor cá nhân (D6) — Trần Nguyên Phong

---

## 1. Nhận xét kỹ thuật (Critique ≤ nửa trang) về thành phần của bạn cùng nhóm

- **Đối tượng nhận xét**: Cụm đa hình tính phí **MC3** của **Trần Gia Huy** (`src/domain/pricing/IPricingPolicy.h`, `TicketPricingPolicy.h/.cpp`, `MonthlyPassPricingPolicy.h/.cpp`).
- **Điểm mạnh (theo P3, P5)**:
  - Tách đa hình rõ bằng interface thuần `IPricingPolicy` (`virtual ~IPricingPolicy() = default`, `override`, `final`), giúp `ParkingSession` tính phí mà không có `switch`/`if` theo `CardKind` (*extensibility* và *substitutability* tốt).
  - `MonthlyPassPricingPolicy` giữ `const MonthlyPass&` (chỉ quan sát, không sở hữu) và có khối `// CAM KẾT:` nêu rõ thứ tự hủy trước `MonthlyPassRegistry` (*lifetime safety*).
- **Điểm cần cải thiện (theo P1, P4, 7 tiêu chí)**:
  1. **Thiếu cam kết viết thành văn & bảo vệ slicing (`IPricingPolicy.h`, `TicketPricingPolicy.h`)**: Hai tệp này chưa có khối `// CAM KẾT:` như quy ước README 3.1/Mục 6.2; `IPricingPolicy` cũng chưa khai báo `protected` cho copy/move như `IStorage`/`IReportExporter` để ngăn *object slicing* nếu vô tình copy qua lớp cơ sở.
  2. **Hard-code loại xe trong `MonthlyPassPricingPolicy::baseFee` (`MonthlyPassPricingPolicy.cpp:20`) — ảnh hưởng *substitutability* & *extensibility***: Khi thẻ tháng hết hạn hoặc bị khóa, hàm viết cứng `ctx.fee.ticketFeeFor(VehicleType::Motorbike)` thay vì `ctx.fee.ticketFeeFor(ctx.vehicleType)`. Hiện tại thẻ tháng chỉ áp dụng cho xe máy nên chưa sai, nhưng nếu Yêu cầu thay đổi Tuần 11 mở rộng thẻ tháng cho ô tô/xe đạp thì dòng này sẽ tính sai giá xe máy bất chấp `PricingContext` đã mang sẵn `ctx.vehicleType`. Ngoài ra, `PricingContext` chứa tham chiếu `const FeeSchedule& fee` nên cần ghi chú rõ chỉ dùng tạm trong phạm vi lời gọi `baseFee`.
- **Đề xuất & Đánh đổi**: Bổ sung khối `// CAM KẾT:` + `protected` copy/move cho `IPricingPolicy`, đổi dòng 20 sang `ctx.fee.ticketFeeFor(ctx.vehicleType)` và thêm bộ `tests/test_huy_*.cpp` phủ ca hết hạn/bị khóa. Đánh đổi gần như bằng 0 (chỉ thêm vài dòng header), đổi lại giữ đúng hợp đồng `PricingContext` khi mở rộng loại xe.

---

## 2. Refactor cá nhân đã kiểm chứng (trên phần sở hữu của Trần Nguyên Phong)

### Vấn đề trước refactor (theo 7 tiêu chí)
Trong `src/domain/ParkingLot.cpp` (dòng 80–117 trước refactor), hai phương thức `ParkingLot::recordGateCash` và `ParkingLot::recordPassCash` **lặp lại nguyên vẹn chuỗi 5 bước Strong Guarantee**:
1. Bỏ qua khoản `0đ` (không tạo `CashEntry`);
2. Tạo và kiểm tra bất biến `CashEntry`;
3. Định dạng dòng sự kiện và gọi `storage_.appendEvent(...)`;
4. Ghi `ledger_.record(...)`;
5. Gọi `persist()`.

Việc nhân đôi quy trình này làm giảm **cohesion** và tăng rủi ro **bảo trì/bất biến**: nếu sau này cần đổi thứ tự ghi log/lưu bản chụp ở một hàm mà quên hàm còn lại sẽ làm thủng Strong Guarantee. Đồng thời, `tests/test_yc3.cpp` chưa có ca test biên cho trường hợp tổng doanh thu trong 1 ca bị tràn số `int64_t` khi cộng dồn hai bút toán lớn.

### Giải pháp sau refactor
1. Tách helper riêng tư `ParkingLot::recordCashInternal(CashCategory, const Money&, bool collectedAtGate, std::optional<SessionId>)` trong `src/domain/ParkingLot.h/.cpp` làm **nguồn sự thật duy nhất** cho chuỗi 5 bước Strong Guarantee; `recordGateCash` và `recordPassCash` chỉ còn 1 dòng ủy thác tường minh, **giữ nguyên 100% chữ ký công khai và định dạng dòng log (`CASH_GATE` / `CASH_PASS`)**.
2. Bổ sung ca test biên `yc3_tong_doanh_thu_ca_tran_so` trong `tests/test_yc3.cpp` chứng minh `ShiftReportGenerator::build()` khi cộng 2 khoản `LLONG_MAX / 2 + 1000` ném `DomainError` sạch sẽ (không gây Undefined Behavior dưới UBSan) và giữ nguyên `currentShiftStart()`.

### Bằng chứng kiểm thử giữ nguyên hành vi
- **Trước refactor** (bản tích hợp `pho/ci-test`): CMake build 0 cảnh báo; `parking_tests` đạt **654 checks, 0 failures** (cả bản thường lẫn ASan+UBSan); `dotnet test` đạt **15/15**.
- **Sau refactor**: CMake build 0 cảnh báo; `parking_tests` đạt **656 checks, 0 failures** (tăng đúng +2 check từ ca biên tràn số, 0 cảnh báo, sạch ASan+UBSan với `ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=print_stacktrace=1`); `dotnet test` giữ nguyên **15/15**. Log chạy thật lưu tại `docs/d5_test_sanitizer_log.txt`.

---

## 3. Khung sẵn cho Báo cáo tác động Yêu cầu thay đổi (Tuần 11)

*(Sẽ điền chi tiết ngay khi giảng viên công bố Yêu cầu thay đổi Tuần 11)*
- **Yêu cầu thay đổi nhận được**: `[Chờ đề Tuần 11]`
- **Các tệp/class PHẢI sửa & lý do**: `[...]`
- **Các tệp/class KHÔNG phải sửa & lý do kiến trúc (P5/tách tầng)**: `[...]`
- **Điểm yếu thiết kế lộ ra (nếu có) & hướng refactor**: `[...]`
