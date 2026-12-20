# Nhật ký sử dụng AI cá nhân (D7) — Trần Hoàng Pho

> **Công cụ**: Claude Code (trợ lý lập trình) trong VS Code.
> **Nguyên tắc**: chỉ ghi các lần dùng AI có bằng chứng trong phiên làm việc. Các mục **[CẦN BỔ SUNG]** do Pho tự điền; Pho phải tự giải thích, trace và chỉnh sửa được mã đứng tên mình khi bảo vệ.

## Phiên 2026-12-20 — Rà soát điều kiện merge và bổ sung hồ sơ

| # | Việc nhờ AI | AI đã làm | Pho kiểm chứng / quyết định |
| :-- | :--- | :--- | :--- |
| 1 | Rà nhánh `TranHoangPho` so với README trước khi merge `main` | Chạy build và 26 test (142 checks), grep danh sách cấm, đối chiếu README, liệt kê thiếu sót | **[CẦN BỔ SUNG]** Pho đọc lại kết quả và xác nhận từng mục |
| 2 | Chạy Sanitizer | Phát hiện `g++` MinGW không có ASan và WSL chưa cài; đề xuất 3 hướng; Pho chọn cài clang trong MSYS2; AI cài và chạy | Pho quyết định hướng cài đặt; kết quả ở `docs/d5_test_sanitizer_log_pho.txt` |
| 3 | Lấy lifetime log thật | AI viết chương trình demo ngoài cây mã nguồn để in log | Pho đối chiếu thứ tự hủy với test `lifetime_log_kich_ban_mat_the` |
| 4 | Dịch `Zone` sang C# | AI viết `Zone.cs`, `ZoneTests.cs` dựa trên `Zone.h/.cpp` và `test_pho_yc4.cpp` | Ban đầu AI chọn so sánh theo `Kind`; Pho yêu cầu "sửa theo hướng an toàn nhất" nên đã đổi sang **so sánh theo tham chiếu** (khớp D3 4.5/10.1/10.2 và bản C++); 12 ca C# đạt. Đã chốt, xem `docs/d3_zone_cpp_vs_csharp_pho.md`. **[CẦN BỔ SUNG]** Pho tự giải thích lại từng phương thức |
| 5 | Soạn tài liệu và PR template | AI soạn khung `debug_pho.md`, `d7_ai_log_pho.md`, bảng so sánh ngữ nghĩa | Pho bổ sung các sự cố domain thật và chỉnh lại nội dung |

## Phiên 2026-12-20 (tiếp) — Gộp Phong + Quý và ghép phần Pho vào ParkingLot

| # | Việc nhờ AI | AI đã làm | Pho quyết định |
| :-- | :--- | :--- | :--- |
| 1 | Gộp nhánh Phong và Quý vào `TranHoangPho` cho test xanh | Gộp 2 nhánh; hợp nhất hai API `DateTime` khác nhau (giữ cả hai); `Types.h` gộp; 8 tệp `test_quy_*` đổi `main` thành hàm | Pho chọn hướng "hợp" (A); nhánh Pho có quyền sửa tệp của Phong/Quý và đã báo hai bạn |
| 2 | Ghép phần Pho vào `ParkingLot`/`ConsoleUI` | Thẻ tháng, phân khu, điều tiết, lưu/nạp `ZONE/CARD/PASS`, menu 4-6, `test_pho_lot.cpp` (573 checks, ASan+UBSan sạch) | Pho cho phép AI tự quyết các chi tiết thuộc phạm vi nhánh Pho (mặc định 50 chỗ, ngưỡng 5, 150 thẻ lượt) |
| 3 | Chưa nối phần Quý/Huy | Hold, vào/ra, tính phí lượt chưa nối vào `ParkingLot` | Pho: để chờ Huy xong rồi nối |

## Phiên 2026-12-19 — Viết phần YC4 + MC2 và thao tác Git (trích từ lịch sử prompt)

| # | Prompt chính (rút gọn) | AI đã làm | Quyết định / kiểm chứng ghi nhận được |
| :-- | :--- | :--- | :--- |
| 1 | "bạn đọc d3 với readme làm tài liệu thôi, code phần của Pho xong push lên nhánh Pho đi" | Viết `Zone`, `TicketCardPool`, `MonthlyPass`, `MonthlyPassRegistry`, `OccupancyAlert`, `ZoneOccupancyMonitor`, `LifetimeTrace`; đổi `INotifier` nhận `OccupancyAlert`; thêm `FailingNotifier`; 23 ca test (`test_pho_yc4.cpp`, `test_pho_mc2.cpp`). Build sạch, 136 checks, push commit `59075b1` | Pho yêu cầu đẩy lên `TranHoangPho`. **[CẦN BỔ SUNG]** Pho tự ghi đã đọc/giải thích được từng class chưa (việc cá nhân, AI không điền thay) |
| 2 | "đã pass hết tất cả test chưa" / "đã đầy đủ nội dung hết chưa" | AI báo thật: chưa chạy được Sanitizer (MinGW thiếu `libasan`), chưa có `CMake`, `DateTime`/`LicensePlate` dùng tạm | Ghi nhận giới hạn; Sanitizer được chạy lại ngày 2026-12-20 bằng clang |
| 3 | "sửa lỗi gia hạn thẻ tháng đi" | AI tự rà mã của mình, phát hiện `renewPass` có thể làm một biển số có 2 thẻ còn hạn; viết bản sửa và test tạm; commit `ed4d20e` | Bản sửa nằm trong bản clone tạm đã xóa nên mất; ngày 2026-12-20 sửa lại trên `TranHoangPho` kèm test khóa lỗi `registry_gia_han_khong_tao_hai_the_cung_bien_so` (xem `debug_pho.md` mục #4) |
| 4 | "giờ làm sao để code tui và Phong gộp lại rồi test xem làm được tới đâu" | AI tạo nhánh tích hợp **chỉ ở máy**, gộp `TranHoangPho` + `TranNguyenPhong_`; xung đột duy nhất ở `tests/test_main.cpp`; kết quả 222 checks, 0 failures | Không push nhánh tích hợp. Kết luận: phần Quý/Huy chưa có nên `ParkingLot` chưa chạy được luồng vào/ra |
| 5 | "rồi sao nó merged lên main nữa rồi" → "xóa lịch sử... trở về trước khi phong merged" | AI xác định PR #3 đã bị merge, đưa `main` về `8e7587d` bằng `--force-with-lease`, kiểm lại bằng cách hỏi GitHub | Pho yêu cầu thao tác này; ghi vào `debug_pho.md` mục #7 như bài học quy trình |
| 6 | "đọc lọc và phân công đúng, viết lại một cái readme cho main" / "mấy fen của tui chưa biết xài git, lập file hướng dẫn từng bước" | AI soạn README theo phân công thành viên, giải thích `CMakeLists.txt`, hướng dẫn clone/tạo nhánh/push | Pho quyết định lấy README trong repo làm chuẩn (bản Pho tải lên là bản cũ); `README.md` và `Readme_YC3.md` còn dùng trong repo |

## AI-audit (Pho) — lỗi bất biến của mã do AI viết

- **Phát hiện**: bất biến "mỗi biển số có tối đa một thẻ tháng còn hiệu lực" được `registerPass` giữ nhưng `renewPass` (do AI viết) làm thủng. Ca test AI viết lúc đầu (`registry_gia_han`) chỉ kiểm gia hạn đơn giản nên không bắt được.
- **Cách phát hiện**: AI rà lại chính mã của mình khi được hỏi "đã pass hết tất cả test chưa", dựng kịch bản `MP-0001` hết hạn → đăng ký `MP-0002` → gia hạn `MP-0001`.
- **Sai lệch thứ hai**: test tạm của `ZoneOccupancyMonitor` có kỳ vọng sai (báo lặp) trong khi mã đúng — AI đã nhầm ở test chứ không ở mã (xem `debug_pho.md` mục #6).
- **Bài học**: test do AI viết cho mã của AI dễ cùng bỏ sót một giả định. Với mỗi bất biến "toàn cục" (theo biển số, theo phân khu) phải có ít nhất một ca test đi qua *mọi* đường thay đổi trạng thái (đăng ký, gia hạn, báo mất, khôi phục).
- **Đã xử lý (2026-12-20)**: sửa `renewPass` và thêm ca test đi qua đường gia hạn; test trượt khi bỏ bản sửa, đạt khi có bản sửa.
