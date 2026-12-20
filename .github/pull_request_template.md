## Mô tả

<!-- Thay đổi gì, thuộc yêu cầu nào (YC1–YC4, MC1–MC3, D3–D7). Commit theo mẫu: [Tên] <Class/Thành phần>: <mô tả ngắn> -->

## Checklist trước khi gộp vào `main`

- [ ] Không push trực tiếp lên `main`; nhánh theo quy ước `<tên>/<việc>` hoặc tên đầu việc đã thống nhất.
- [ ] Biên dịch sạch với `-std=c++17 -Wall -Wextra -Wpedantic`, không cảnh báo mới do phần mình thêm.
- [ ] Toàn bộ bộ test tự động xanh (`build.ps1` hoặc `parking_tests`), 0 failures.
- [ ] Đã chạy Sanitizer (`-fsanitize=address,undefined`), không có lỗi; log lưu ở `docs/`.
- [ ] Mã mới tuân quy ước: include guard `PARKING_*_H`, không `using namespace` trong `.h`, không `new`/`delete` sở hữu trần, không `shared_ptr`/`dynamic_cast`, khối `// CAM KẾT:` cho class quan trọng.
- [ ] Domain không `#include` I/O hoặc `infrastructure/`/`presentation/`; `ConsoleUI` không chứa quy tắc nghiệp vụ.
- [ ] Nếu đổi chữ ký `.h` đã thống nhất: đã mở issue chốt cả nhóm và cập nhật D3.
- [ ] Nếu sửa tệp của thành viên khác: người sở hữu đã duyệt.
- [ ] Phần dịch C# (nếu có): `dotnet test port_csharp/Parking.Translation.Tests` xanh.
- [ ] Hồ sơ: `docs/debug_<tên>.md`, nhật ký AI (D7) đã cập nhật; không commit `build/`, `bin/`, `obj/`, `data/*`.
- [ ] Có ít nhất 1 thành viên duyệt PR.

## Cách kiểm chứng

<!-- Lệnh đã chạy và kết quả (số test, số checks, log Sanitizer). -->
