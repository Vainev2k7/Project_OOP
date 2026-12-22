# Nhật ký Debug cá nhân (D5) — Nguyễn Văn Thiện Quý

> **Phạm vi phụ trách**: YC2 (Lệnh tạm giữ xuất bãi), MC1 (value object nền `Money`, `DateTime`/`TimeOfDay`, `LicensePlate`, `FeeSchedule`, `ExitQuote`; đồng hồ `IClock`/`SystemClock`/`FakeClock`; luồng cổng trong `ParkingLot`), bản dịch C# `Money`, `FeeSchedule`.
> **Nguyên tắc**: chỉ ghi các sự cố có bằng chứng chạy thật (lệnh, thông báo lỗi, kết quả test).
---

## Sự cố #1 — `operator+` của `Money` lệch `noexcept` giữa `.h` và `.cpp` (MC1 / cam kết không tràn ngầm)

- **Triệu chứng**: biên dịch `tests/test_quy_money.cpp` dừng với
  `error: declaration of 'parking::Money parking::Money::operator+(const parking::Money&) const noexcept' has a different exception specifier`,
  kèm `note: from previous declaration ... operator+(const parking::Money&) const` trong `Money.h`.
- **Chẩn đoán**: `.cpp` viết `noexcept` nhưng `.h` thì không. Đây không chỉ là lỗi gõ: `operator+` **có thể ném** `DomainError` khi cộng tràn `int64_t`, nên hứa `noexcept` là sai. Nếu để `noexcept` mà hàm ném, chương trình gọi `std::terminate` thay vì báo lỗi nghiệp vụ.
- **Cách khắc phục**: bỏ `noexcept` ở `Money.cpp` cho khớp `Money.h`. Chỉ giữ `noexcept` ở các hàm chắc chắn không ném (`subFloorZero`, các getter, các toán tử so sánh).
- **Kiểm chứng**: biên dịch lại với `-std=c++17 -Wall -Wextra -Wpedantic`: 0 lỗi, 0 cảnh báo. Ca `MAX + 1` trong `test_quy_money.cpp` vẫn bắt được `DomainError`.

## Sự cố #2 — Cảnh báo `extra tokens at end of #endif directive` (quy ước header)

- **Triệu chứng**: `src/domain/value/Money.h:29:8: warning: extra tokens at end of '#endif' directive [-Wendif-labels]`.
- **Chẩn đoán**: viết `#endif PARKING_DOMAIN_MONEY_H`. Phần sau `#endif` không phải chú thích nên `-Wpedantic` báo.
- **Cách khắc phục**: đổi thành `#endif  // PARKING_DOMAIN_MONEY_H`, theo mẫu include guard trong README Mục 3.1.
- **Kiểm chứng**: biên dịch lại, hết cảnh báo (README yêu cầu biên dịch sạch 0 cảnh báo).

## Sự cố #3 — Test cộng tiền trượt: `Money(4000) + Money(50000)` không ra `54000` (MC1)

- **Triệu chứng**: chạy `.\test_quy_money.exe` in
  `tests/test_quy_money.cpp:10 CHECK(((Money(4000) + Money(50000)).vnd()) == (54000)) trượt`, `echo $LASTEXITCODE` ra `1`.
- **Chẩn đoán**: lỗi nằm trong cài đặt `Money` (constructor hoặc `operator+`), không phải trong test, vì dữ liệu test
  khớp README (4.000đ + 50.000đ = 54.000đ). Cách khoanh vùng đã dùng: so `Money.cpp` với ba điểm mấu chốt
  (constructor gán `vnd_` trong danh sách khởi tạo, getter `vnd()` trả đúng `vnd_`, `operator+` cộng `vnd_` của mình với `other.vnd_`).
- **Cách khắc phục**: đã sửa trong `src/domain/value/Money.cpp`. Dòng sai cụ thể không còn được lưu lại
  (bản lỗi chưa commit, lịch sử chỉnh sửa cục bộ không còn).
- **Kiểm chứng**: chạy lại, mã thoát `0`; sau đó bổ sung đủ 3 nhóm ca hợp lệ / biên / cố tình vi phạm cho `Money`
  (`test_quy_money.cpp`). Thử lại có chủ đích: đổi `if (vnd < 0)` thành `if (vnd <= 0)` thì test trượt, trả lại thì đạt.
- **Bài học**: commit sau mỗi bước sửa lỗi để giữ được bằng chứng "trước / sau".

## Sự cố #4 — `#include <limits>` đặt bên trong `main()` (biên dịch test)

- **Triệu chứng**: `C:/msys64/ucrt64/include/c++/15.2.0/limits:165:1: error: 'namespace' definition is not allowed here`, kèm `warning: empty parentheses were disambiguated as a function declaration [-Wvexing-parse]` tại `int main()`.
- **Chẩn đoán**: `#include` là **dán nguyên văn** nội dung tệp vào đúng chỗ đó. Đặt trong thân `main()` thì cả `namespace std { ... }` bị dán vào giữa hàm, mà C++ không cho định nghĩa namespace trong hàm.
- **Cách khắc phục**: đưa mọi `#include` lên đầu tệp, đúng thứ tự README Mục 3.1 (header của chính tệp → header dự án → thư viện chuẩn).
- **Kiểm chứng**: biên dịch sạch; `test_quy_money.exe` mã thoát `0`.

## Sự cố #5 — Macro `CHECK_THROWS` nhận sai số đối số khi dùng ngoặc nhọn

- **Triệu chứng**: `CHECK_THROWS(DateTime{1969, 1, 1, 0, 0, 0}, DomainError)` báo lỗi số đối số của macro.
- **Chẩn đoán**: bộ tiền xử lý tách đối số macro theo dấu phẩy; chỉ ngoặc **tròn** mới "bảo vệ" dấu phẩy bên trong, ngoặc nhọn `{}` thì không. Macro nhận 7 đối số thay vì 2.
- **Cách khắc phục**: dùng `DateTime(1969, 1, 1, 0, 0, 0)`. Với ca cần nhiều câu lệnh (ví dụ gán `Money(-1)` vào spec), dùng `try/catch` riêng thay vì nhét vào macro.
- **Kiểm chứng**: `test_quy_datetime.cpp` và `test_quy_fee.cpp` biên dịch và chạy đạt.

## Sự cố #6 — Xung đột với "Khung dự án chung": `DateTime(int)` và `FakeClock::advanceSeconds` không tồn tại (tích hợp đa thành viên)

- **Triệu chứng**:
  1. `git merge origin/main` báo 9 tệp `both added`: `DateTime.h`, `IClock.h`, `DomainError.h`, `FakeClock.h`, `TestHarness.h`, `SystemClock.h/.cpp`, `.gitignore`…
  2. Sau khi chọn giữ bản của mình, `tests/test_smoke.cpp` (của khung chung) báo `no instance of constructor "parking::DateTime::DateTime" matches the argument list — argument types are: (int)` và `class "parking::fake::FakeClock" has no member "advanceSeconds"`.
  3. Cả 8 tệp `test_quy_*.cpp` báo `identifier "testFailures" is undefined`.
- **Chẩn đoán**: khung chung dùng `DateTime(int64_t epochSeconds)`, `epochSeconds()`, `FakeClock::advanceSeconds`, và `TestHarness.h` kiểu `TEST_CASE`/`RUN_TEST`. Bản của Quý dùng constructor 6 số, `set()` và harness tạm có `testFailures()`. Khung chung là **hợp đồng của nhóm**; ghi đè nó làm hỏng test của người khác.
- **Cách khắc phục**: hủy merge (`git merge --abort`; code của Quý đã commit trước nên không mất), đẩy lên nhánh riêng và mở PR thay vì tự gộp. Bản tích hợp `pho/ci-test` bổ sung `explicit DateTime(int64_t epochSeconds = 0)`, `epochSeconds()`, `FakeClock::advanceSeconds`/`setNow`, và chuyển `test_quy_*.cpp` sang `TEST_CASE`.
- **Kiểm chứng**: trên `pho/ci-test`, `cmake --build` bản Debug với `-fsanitize=address,undefined` rồi chạy `parking_tests`: **654 checks, 0 failures**.
- **Bài học**: commit trước khi merge; đọc `git status` (staged / not staged / untracked) trước mỗi thao tác; không tự ghi đè tệp dùng chung.

## Sự cố #7 — `SystemClock` của khung chung đọc giờ UTC (quy tắc đóng cổng 22:00)

- **Triệu chứng**: bản `SystemClock.cpp` của khung chung tạo giờ bằng `DateTime(duration_cast<seconds>(system_clock::now().time_since_epoch()).count())`.
- **Chẩn đoán**: `time_since_epoch()` là số giây tính theo **UTC**. Việt Nam là UTC+7, nên 22:00 giờ địa phương là 15:00 UTC: cổng sẽ đóng lệch 7 tiếng so với README 3.2.
- **Cách khắc phục**: giữ bản đọc giờ địa phương bằng `std::localtime` (chỉ ở tầng infrastructure, domain vẫn không include `<ctime>`).
- **Kiểm chứng**: chạy thử thủ công `SystemClock().now()` in đúng giờ đồng hồ trên máy. Không có test tự động vì README cấm test dùng đồng hồ thật.

## Sự cố #8 — Bản dịch C# dùng `DomainException` và tự định nghĩa `VehicleType` (phần dịch C#)

- **Triệu chứng**: PR #5 (`quy/csharp-money-fee` → `main`) thêm `DomainException.cs`, `VehicleType.cs` và 2 tệp `.csproj` riêng, trong khi nhánh tích hợp `pho/ci-test` đã có `DomainError.cs`, `ParkingTypes.cs` (chứa `VehicleType`) và `.csproj` của Phong. Ghép vào sẽ có hai kiểu `VehicleType` trùng tên → lỗi biên dịch, và lớp lỗi lệch tên với `parking::DomainError` của C++.
- **Chẩn đoán**: viết bản dịch trước khi xem project C# chung; đặt tên theo thói quen C# (đuôi `Exception`) thay vì theo hợp đồng C++ (README Mục 4: dịch phải giữ nguyên hợp đồng).
- **Cách khắc phục**: đóng PR #5, xóa nhánh `quy/csharp-money-fee`. Tạo nhánh riêng `quy/ci-csharp` từ `pho/ci-test`, chỉ **thêm** 7 tệp của Quý (`Money.cs`, `FeeScheduleSpec.cs`, `FeeSchedule.cs` và 4 tệp test), đổi mọi `DomainException` → `DomainError`, dùng `VehicleType` có sẵn (giá trị `Bicycle = 0, Motorbike = 1, Car = 2` khớp chỉ số mảng giá vé).
- **Kiểm chứng**: `git diff --stat origin/pho/ci-test` chỉ liệt kê 7 tệp mới; `dotnet test port_csharp/Parking.Translation.Tests`: **130/130 đạt** (115 ca của Quý + 15 ca sẵn có của nhóm).Trong tab Action trên github đã hiện tích xanh

## Sự cố #9 — Chuyển nhánh bị chặn vì thay đổi đã stage đi theo (Git)

- **Triệu chứng**: `git switch -c quy/csharp-money-fee origin/main` báo `error: Your local changes to the following files would be overwritten by checkout: .gitignore`; chạy `git restore .gitignore` rồi thử lại vẫn báo y hệt. Sau khi chuyển được, `demo/demo_quy.cpp` hiện chữ `A` trên nhánh mới.
- **Chẩn đoán**: thay đổi đã `git add` (staged) đi theo khi chuyển nhánh; `git restore <tệp>` không có `--staged` chỉ bỏ phần chưa stage.
- **Cách khắc phục**: `git restore --staged --worktree .gitignore`; `git restore --staged demo/demo_quy.cpp`; thêm `demo/`, `bin/`, `obj/` vào `.gitignore`.
- **Kiểm chứng**: `git status` chỉ còn các tệp định commit; commit không chứa `demo/`, `bin/`, `obj/` hay `.exe`.
