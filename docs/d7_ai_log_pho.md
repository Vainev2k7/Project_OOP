# Nhật ký sử dụng AI cá nhân (D7) — Trần Hoàng Pho

> **Công cụ**: Claude Code (trợ lý lập trình) trong VS Code.
> **Nguyên tắc**: chỉ ghi các lần dùng AI có bằng chứng trong phiên làm việc. Các mục **[CẦN BỔ SUNG]** do Pho tự điền; Pho phải tự giải thích, trace và chỉnh sửa được mã đứng tên mình khi bảo vệ.

## Phiên 2026-12-20 — Rà soát điều kiện merge và bổ sung hồ sơ

| # | Việc nhờ AI | AI đã làm | Pho kiểm chứng / quyết định |
| :-- | :--- | :--- | :--- |
| 1 | Rà nhánh `TranHoangPho` so với README trước khi merge `main` | Chạy build và 25 test (136 checks), grep danh sách cấm, đối chiếu README, liệt kê thiếu sót | **[CẦN BỔ SUNG]** Pho đọc lại kết quả và xác nhận từng mục |
| 2 | Chạy Sanitizer | Phát hiện `g++` MinGW không có ASan và WSL chưa cài; đề xuất 3 hướng; Pho chọn cài clang trong MSYS2; AI cài và chạy | Pho quyết định hướng cài đặt; kết quả ở `docs/d5_test_sanitizer_log_pho.txt` |
| 3 | Lấy lifetime log thật | AI viết chương trình demo ngoài cây mã nguồn để in log | Pho đối chiếu thứ tự hủy với test `lifetime_log_kich_ban_mat_the` |
| 4 | Dịch `Zone` sang C# | AI viết `Zone.cs`, `ZoneTests.cs` dựa trên `Zone.h/.cpp` và `test_pho_yc4.cpp` | AI chọn **so sánh theo định danh (`Kind`)**, **[CẦN XÁC NHẬN]** Pho và nhóm đồng ý hay đổi; xem `docs/d3_zone_cpp_vs_csharp_pho.md`. **[CẦN BỔ SUNG]** Pho tự giải thích lại từng phương thức |
| 5 | Soạn tài liệu và PR template | AI soạn khung `debug_pho.md`, `d7_ai_log_pho.md`, bảng so sánh ngữ nghĩa | Pho bổ sung các sự cố domain thật và chỉnh lại nội dung |

## **[CẦN BỔ SUNG]** Các lần dùng AI trước đó

Ghi các lần dùng AI khi viết `Zone`, `TicketCardPool`, `MonthlyPass`, `MonthlyPassRegistry`, `ZoneOccupancyMonitor`, `LifetimeTrace` (commit `59075b1`): prompt chính, phần AI đề xuất, phần Pho giữ/sửa/bỏ và lý do.

## **[CẦN BỔ SUNG]** AI-audit

Nếu Pho phụ trách bản AI-audit của nhóm: nêu ít nhất một lỗi bất biến, sở hữu, dispatch hoặc sai lệch ngữ nghĩa bản dịch mà AI đã bỏ sót hoặc làm sai, cách phát hiện và cách sửa.
