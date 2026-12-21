# Nhật ký Debug cá nhân (D5) — Trần Hoàng Pho

> **Phạm vi phụ trách**: YC4 (Thông báo mức lấp đầy phân khu), MC2 (thẻ tháng, kho thẻ lượt, phân khu, lifetime log), bản dịch C# `Zone`.
> **Nguyên tắc**: chỉ ghi các sự cố có bằng chứng chạy thật (lệnh, thông báo lỗi, tệp log). Các mục đánh dấu **[CẦN BỔ SUNG]** là phần Pho tự điền từ trải nghiệm riêng; không điền thay.

---

## Sự cố #1 — Không chạy được Sanitizer với `g++` MinGW (MC2 / bằng chứng an toàn vòng đời)

- **Triệu chứng**: `.\build.ps1 -Asan` dừng ở bước liên kết:
  `ld.exe: cannot find -lasan` và `cannot find -lubsan`, kết thúc `collect2.exe: error: ld returned 1 exit status`.
- **Chẩn đoán**: bản `g++` của MSYS2 ucrt64 (MinGW-w64) không đi kèm thư viện runtime của AddressSanitizer/UBSan. WSL cũng chưa được cài trên máy (`Windows Subsystem for Linux is not installed`) nên không dùng được đường Linux mà README mô tả.
- **Cách khắc phục**: cài `mingw-w64-clang-x86_64-clang` và `mingw-w64-clang-x86_64-compiler-rt` bằng `pacman`, biên dịch bộ test bằng `clang++ -fsanitize=address,undefined -fno-sanitize-recover=undefined`.
- **Kiểm chứng**: 26 ca / 142 checks, mã thoát 0, không có `runtime error` và không có báo cáo AddressSanitizer. Số liệu hiện tại: `docs/d5_report_pho.md`.
- **Hạn chế còn lại**: LeakSanitizer không được hỗ trợ trên Windows, nên đã bổ sung bộ đếm cấp phát (sự cố #8). Cần chạy trên Linux nếu giảng viên yêu cầu đúng LSan (`detect_leaks=1`).

## Sự cố #2 — Test lifetime log chỉ giữ log trong bộ nhớ, không có bản chạy thật để nộp (MC2 / D5)

- **Triệu chứng**: test `lifetime_log_kich_ban_mat_the` kiểm tra 5 dòng log nhưng gom vào `std::vector` qua `LifetimeTrace::setSink`, nên khi chạy bộ test không thấy dòng `[CREATE]` / `[LOCK]` / `[DESTROY]` nào để đưa vào D5.
- **Chẩn đoán**: `LifetimeTrace` mặc định không ghi gì khi chưa có sink (no-op có chủ đích, để domain không phụ thuộc I/O).
- **Cách khắc phục**: dùng chương trình demo ngoài cây mã nguồn, đặt sink in ra `std::cout`, chạy đúng kịch bản của test (đăng ký → báo mất → hết phạm vi). Không sửa mã nguồn domain.
- **Kiểm chứng**: thứ tự `CREATE MP-0001`, `CREATE MP-0002`, `LOCK MP-0001`, rồi `DESTROY MP-0001`, `DESTROY MP-0002` khớp với test. Log hiện tại: `docs/d5_report_pho.md` mục 4.

## Sự cố #3 — Khung C# nhắm `net8.0` nhưng máy chỉ có runtime .NET 10 (bản dịch `Zone`)

- **Triệu chứng**: `dotnet test` dừng với `Framework 'Microsoft.NETCore.App', version '8.0.0' (x64)` không tìm thấy; chỉ có `10.0.14`.
- **Chẩn đoán**: SDK .NET 10 biên dịch được `net8.0` nhưng không chạy được test nếu thiếu runtime 8.
- **Cách khắc phục**: cài `Microsoft.DotNet.SDK.8` (8.0.428); giữ nguyên `net8.0` trong `.csproj` theo yêu cầu README.
- **Kiểm chứng**: `dotnet test port_csharp/Parking.Translation.Tests` → 12 ca đạt, 0 lỗi, build 0 cảnh báo.

---

## Sự cố #4 — `renewPass` có thể tạo hai thẻ tháng còn hạn cho cùng một biển số (MC2 / bất biến `MonthlyPassRegistry`)

- **Nguồn**: lịch sử phiên làm việc 2026-12-19 (rà soát mã đã viết, kiểm bằng test tạm dùng stub `DateTime`/`LicensePlate`).
- **Bối cảnh**: `registerPass` chặn đăng ký khi biển số đã có thẻ còn hiệu lực (`findValidByPlate`). Nhưng thẻ hết hạn thì biển số đó được đăng ký thẻ mới.
- **Triệu chứng (kịch bản)**: `MP-0001` hết hạn ngày 30; ngày 35 đăng ký `MP-0002` cho cùng biển số (hợp lệ); ngày 36 gọi `renewPass("MP-0001")`. Kết quả hiện tại: gia hạn thành công → biển số có **hai** thẻ còn hiệu lực, phá bất biến "mỗi biển số tối đa một thẻ còn hiệu lực".
- **Nguyên nhân**: `renewPass` chỉ kiểm thẻ đang gia hạn (`MonthlyPass::renew` ném nếu bị khóa), không kiểm các thẻ khác cùng biển số.
- **Cách sửa (đã áp dụng)**: trong `renewPass`, trước khi gọi `renew`, duyệt các thẻ khác cùng biển số còn `isActive()` và còn `covers(now)` thì ném `DomainError`; gia hạn chính thẻ đang dùng (`MP-0003` trong test) hoặc thẻ của biển số khác vẫn chạy. Một bản sửa tương tự từng làm ở bản clone tạm (commit `ed4d20e`) đã mất khi xóa clone; bản hiện tại được viết lại trên nhánh `TranHoangPho`.
- **Trạng thái hiện tại**: **ĐÃ SỬA** trong `MonthlyPassRegistry::renewPass`. Test khóa lỗi `registry_gia_han_khong_tao_hai_the_cung_bien_so`: đăng ký lại sau hết hạn, gia hạn thẻ cũ phải ném và không đổi `validTo`; gia hạn thẻ đang dùng và thẻ biển khác vẫn chạy. Đã kiểm: bỏ bản sửa thì test trượt 3 check (142 checks, 3 failures); có bản sửa thì 142 checks, 0 failures, ASan và UBSan sạch.
- **Chi tiết khi sửa**: điều kiện so sánh ngày nên viết `today.date() <= other.validTo()` vì `DateTime` tạm lúc đó chưa có `operator>=` (lỗi biên dịch gặp thật: `no match for 'operator>='`).

## Sự cố #5 — Đường dẫn `#include` sai sau khi đổi tên thư mục hạ tầng

- **Nguồn**: lịch sử phiên 2026-12-19.
- **Triệu chứng**: `fatal error: infra/ConsoleNotifier.h: No such file or directory` khi build test tạm.
- **Nguyên nhân**: nhóm thống nhất thư mục `src/infrastructure/` (README), còn mã/ test tạm vẫn dùng tên cũ `infra/`.
- **Cách sửa**: đổi thành `#include "infrastructure/ConsoleNotifier.h"`.

## Sự cố #6 — Kỳ vọng sai trong test tạm của `ZoneOccupancyMonitor`

- **Nguồn**: lịch sử phiên 2026-12-19.
- **Triệu chứng**: test tạm báo `FAIL line 46: rec.alerts().size()==1`.
- **Chẩn đoán**: lỗi nằm ở **kỳ vọng của test**, không ở mã: sau khi mức lấp đầy đi lên rồi xuống dưới ngưỡng, rồi lại lên ngưỡng, monitor phải báo "sắp đầy" lần nữa (chỉ chống báo lặp khi mức không đổi).
- **Kết quả**: mã giữ nguyên; ca test chính thức `monitor_dung_ba_canh_bao_khong_lap` kiểm đúng 3 cảnh báo, không lặp.

## Sự cố #7 — PR vào `main` bị gộp khi chưa qua duyệt (quy trình nhóm)

- **Nguồn**: lịch sử phiên 2026-12-19.
- **Triệu chứng**: PR #3 (từ `TranHoangPho`) bị merge vào `main` dù README yêu cầu có người duyệt và chạy Sanitizer trước.
- **Cách xử lý**: `main` được đưa về commit `8e7587d` (khung dự án chung) bằng `--force-with-lease`; các nhánh `TranHoangPho`, `TranNguyenPhong_`, `NguyenVanThienQuy` giữ nguyên. Ai đã `pull` `main` trong thời gian đó phải `git fetch` rồi `git reset --hard origin/main`.
- **Bài học**: chỉ mở PR khi đã đủ checklist trong `.github/pull_request_template.md`.

## Sự cố #8 — Không kiểm được rò rỉ bộ nhớ trên Windows (MC2)

- **Triệu chứng**: ASan trên Windows không kèm LeakSanitizer, WSL chưa cài.
- **Cách khắc phục**: `tools/leak_check.cpp` thay `operator new/delete` bằng bản có đếm, chạy bộ test hai lượt và so số khối còn sống; liên kết `-static` để cấp phát của libstdc++ cũng đi qua bộ đếm.
- **Kiểm chứng**: 0 khối rò rỉ; chạy `--selftest` (cố ý rò một khối) thì bộ đếm báo 1.

## Sự cố #9 — Thẻ tháng đã báo mất vẫn được miễn tiền sau khi tích hợp (MC2 / MC3)

- **Nguồn**: rà mã khi ghép nhánh `huy/pricing-session` (2026-12-21), phát hiện bằng đọc mã.
- **Nguyên nhân**: `MonthlyPass::covers` chỉ xét thời hạn, không xét khóa; `MonthlyPassPricingPolicy` chỉ gọi `covers`.
- **Cách sửa**: chính sách kiểm thêm `pass_.isActive()`.
- **Kiểm chứng**: ca `flow_mat_the_thang_khi_xe_trong_bai` yêu cầu thu 4.000đ khi ra bằng thẻ đã khóa.
