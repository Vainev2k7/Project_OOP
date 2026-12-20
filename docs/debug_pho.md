# Nhật ký Debug cá nhân (D5) — Trần Hoàng Pho

> **Phạm vi phụ trách**: YC4 (Thông báo mức lấp đầy phân khu), MC2 (thẻ tháng, kho thẻ lượt, phân khu, lifetime log), bản dịch C# `Zone`.
> **Nguyên tắc**: chỉ ghi các sự cố có bằng chứng chạy thật (lệnh, thông báo lỗi, tệp log). Các mục đánh dấu **[CẦN BỔ SUNG]** là phần Pho tự điền từ trải nghiệm riêng; không điền thay.

---

## Sự cố #1 — Không chạy được Sanitizer với `g++` MinGW (MC2 / bằng chứng an toàn vòng đời)

- **Triệu chứng**: `.\build.ps1 -Asan` dừng ở bước liên kết:
  `ld.exe: cannot find -lasan` và `cannot find -lubsan`, kết thúc `collect2.exe: error: ld returned 1 exit status`.
- **Chẩn đoán**: bản `g++` của MSYS2 ucrt64 (MinGW-w64) không đi kèm thư viện runtime của AddressSanitizer/UBSan. WSL cũng chưa được cài trên máy (`Windows Subsystem for Linux is not installed`) nên không dùng được đường Linux mà README mô tả.
- **Cách khắc phục**: cài `mingw-w64-clang-x86_64-clang` và `mingw-w64-clang-x86_64-compiler-rt` bằng `pacman`, biên dịch bộ test bằng `clang++ -fsanitize=address,undefined -fno-sanitize-recover=undefined`.
- **Kiểm chứng**: 25 ca / 136 checks, mã thoát 0, không có `runtime error` và không có báo cáo AddressSanitizer. Log đầy đủ: `docs/d5_test_sanitizer_log_pho.txt`.
- **Hạn chế còn lại**: LeakSanitizer không được hỗ trợ trên Windows, nên chưa có bằng chứng "không rò rỉ" theo nghĩa LSan. Cần chạy lại trên Linux/WSL nếu giảng viên yêu cầu `detect_leaks=1`.

## Sự cố #2 — Test lifetime log chỉ giữ log trong bộ nhớ, không có bản chạy thật để nộp (MC2 / D5)

- **Triệu chứng**: test `lifetime_log_kich_ban_mat_the` kiểm tra 5 dòng log nhưng gom vào `std::vector` qua `LifetimeTrace::setSink`, nên khi chạy bộ test không thấy dòng `[CREATE]` / `[LOCK]` / `[DESTROY]` nào để đưa vào D5.
- **Chẩn đoán**: `LifetimeTrace` mặc định không ghi gì khi chưa có sink (no-op có chủ đích, để domain không phụ thuộc I/O).
- **Cách khắc phục**: dùng chương trình demo ngoài cây mã nguồn, đặt sink in ra `std::cout`, chạy đúng kịch bản của test (đăng ký → báo mất → hết phạm vi). Không sửa mã nguồn domain.
- **Kiểm chứng**: thứ tự `CREATE MP-0001`, `CREATE MP-0002`, `LOCK MP-0001`, rồi `DESTROY MP-0001`, `DESTROY MP-0002` khớp với test. Log: `docs/d5_lifetime_log_mc2_pho.txt`.

## Sự cố #3 — Khung C# nhắm `net8.0` nhưng máy chỉ có runtime .NET 10 (bản dịch `Zone`)

- **Triệu chứng**: `dotnet test` dừng với `Framework 'Microsoft.NETCore.App', version '8.0.0' (x64)` không tìm thấy; chỉ có `10.0.14`.
- **Chẩn đoán**: SDK .NET 10 biên dịch được `net8.0` nhưng không chạy được test nếu thiếu runtime 8.
- **Cách khắc phục**: cài `Microsoft.DotNet.SDK.8` (8.0.428); giữ nguyên `net8.0` trong `.csproj` theo yêu cầu README.
- **Kiểm chứng**: `dotnet test port_csharp/Parking.Translation.Tests` → 13 ca đạt, 0 lỗi, build 0 cảnh báo.

---

## **[CẦN BỔ SUNG]** Sự cố về mã domain do Pho tự gặp

Phần này dành cho các lỗi thực tế khi viết `Zone`, `TicketCardPool`, `MonthlyPass`, `MonthlyPassRegistry`, `ZoneOccupancyMonitor` (ví dụ lỗi lặp cảnh báo, lỗi biên 23:59:59, cô lập lỗi `INotifier`). Với mỗi sự cố ghi: bối cảnh, triệu chứng, nguyên nhân, cách sửa và tên ca test khóa lỗi (các ca hiện có: `monitor_dung_ba_canh_bao_khong_lap`, `monitor_co_lap_loi_notifier`, `pass_het_han_dung_bien_23_59_59`, `registry_bao_mat_the_ma_khong_cap_lai`).
