# Nhật ký sử dụng AI cá nhân (D7) — Trần Hoàng Pho

> **Công cụ**: Claude Code (trợ lý lập trình) trong Visual Studio Code.
> **Nguyên tắc ghi nhận**: chỉ ghi các lần sử dụng AI có bằng chứng trong phiên làm việc; mỗi mục nêu yêu cầu, sản phẩm của AI và quyết định của người phụ trách.
> **Về phần giải thích mã**: các đoạn "Diễn giải" bên dưới do AI soạn nháp theo kịch bản nội dung của Pho; Pho đối chiếu với mã nguồn và chịu trách nhiệm khi bảo vệ.

## Phiên 2026-12-20 — Rà soát điều kiện merge và bổ sung hồ sơ

| # | Việc nhờ AI | AI đã làm | Pho kiểm chứng / quyết định |
| :-- | :--- | :--- | :--- |
| 1 | Đối chiếu nhánh `TranHoangPho` với README và D3 trước khi hợp nhất vào `main` | Biên dịch, chạy 26 ca kiểm thử (142 checks), tìm các cấu trúc bị cấm, đối chiếu từng điều khoản README, lập danh sách điểm chưa phù hợp | Pho rà soát danh sách, quyết định mức ưu tiên xử lý từng điểm (xem các mục tiếp theo) |
| 2 | Chạy Sanitizer | Phát hiện `g++` MinGW không có ASan và WSL chưa cài; đề xuất 3 hướng; Pho chọn cài clang trong MSYS2; AI cài và chạy | Pho quyết định hướng cài đặt; kết quả ở `docs/d5_report_pho.md` |
| 3 | Lấy lifetime log thật | AI viết chương trình demo ngoài cây mã nguồn để in log | Pho đối chiếu thứ tự hủy với test `lifetime_log_kich_ban_mat_the` |
| 4 | Chuyển `Zone` sang C# | AI viết `Zone.cs`, `ZoneTests.cs` dựa trên `Zone.h/.cpp` và `test_pho_yc4.cpp` | Ban đầu AI chọn so sánh theo `Kind`; Pho yêu cầu chọn phương án an toàn nhất nên đã đổi sang **so sánh theo tham chiếu** (khớp D3 4.5/10.1/10.2 và bản C++); 12 ca C# đạt. Đã chốt, xem `docs/d3_zone_cpp_vs_csharp_pho.md`. Diễn giải từng phương thức: xem mục "Diễn giải `Zone`" bên dưới |
| 5 | Soạn tài liệu và PR template | AI soạn khung `debug_pho.md`, `d7_ai_log_pho.md`, bảng so sánh ngữ nghĩa | Pho bổ sung các sự cố domain thật và chỉnh lại nội dung |

## Phiên 2026-12-20 (tiếp) — Gộp Phong + Quý và ghép phần Pho vào ParkingLot

| # | Việc nhờ AI | AI đã làm | Pho quyết định |
| :-- | :--- | :--- | :--- |
| 1 | Gộp nhánh Phong và Quý vào `TranHoangPho` cho test xanh | Gộp 2 nhánh; hợp nhất hai API `DateTime` khác nhau (giữ cả hai); `Types.h` gộp; 8 tệp `test_quy_*` đổi `main` thành hàm | Pho chọn hướng "hợp" (A); nhánh Pho có quyền sửa tệp của Phong/Quý và đã báo hai bạn |
| 2 | Ghép phần Pho vào `ParkingLot`/`ConsoleUI` | Thẻ tháng, phân khu, điều tiết, lưu/nạp `ZONE/CARD/PASS`, menu 4-6, `test_pho_lot.cpp` (573 checks, ASan+UBSan sạch) | Pho ủy quyền AI quyết định các chi tiết thuộc phạm vi nhánh Pho (mặc định 50 chỗ, ngưỡng 5, 150 thẻ lượt) |
| 3 | Chưa nối phần Quý/Huy | Hold, vào/ra, tính phí lượt chưa nối vào `ParkingLot` | Pho quyết định chờ Huy hoàn thành rồi mới nối |

## Phiên 2026-12-21 — Tích hợp phần của cả bốn thành viên

| # | Việc nhờ AI | AI đã làm | Pho quyết định |
| :-- | :--- | :--- | :--- |
| 1 | Gộp nhánh `huy/pricing-session` và hoàn thiện toàn bộ luồng nghiệp vụ | Sửa các chỗ lệch tên giữa mã của Huy và lớp của Quý; `ExitQuote` mang thêm lý do ra; nối vào/ra, tạm giữ, qua đêm, biểu phí vào `ParkingLot`/`ConsoleUI`; bỏ `occupyZone/releaseZone` và menu thu tiền demo; thêm `test_flow.cpp` (654 checks, ASan+UBSan sạch) | Pho yêu cầu tổng hợp toàn bộ hệ thống; thống nhất mốc đóng cổng 22:00 theo README (có khác biệt so với D3) |
| 2 | Dịch nốt phần C# | AI dịch thử `Money`, `FeeSchedule`, `IPricingPolicy`, `TicketPricingPolicy` | Pho yêu cầu xóa bản dịch này vì thuộc phần việc của Quý và Huy; hai bạn tự thực hiện |
| 3 | Kiểm rò rỉ bộ nhớ trên Windows | `tools/leak_check.cpp`, `tools/check_all.ps1`; 0 khối rò rỉ | Pho quyết định chưa mở PR; cả nhóm kiểm tra trên máy Pho trước |

## Phiên 2026-12-19 — Viết phần YC4 + MC2 và thao tác Git (trích từ lịch sử prompt)

| # | Prompt chính (rút gọn) | AI đã làm | Quyết định / kiểm chứng ghi nhận được |
| :-- | :--- | :--- | :--- |
| 1 | Sử dụng D3 và README làm đặc tả, cài đặt toàn bộ các thành phần thuộc phần việc của Pho và đẩy lên nhánh cá nhân | Viết `Zone`, `TicketCardPool`, `MonthlyPass`, `MonthlyPassRegistry`, `OccupancyAlert`, `ZoneOccupancyMonitor`, `LifetimeTrace`; đổi `INotifier` nhận `OccupancyAlert`; thêm `FailingNotifier`; 23 ca test (`test_pho_yc4.cpp`, `test_pho_mc2.cpp`). Build sạch, 136 checks, push commit `59075b1` | Pho yêu cầu đẩy lên `TranHoangPho`. Diễn giải các lớp chính: xem mục "Diễn giải các lớp" bên dưới |
| 2 | Yêu cầu đánh giá mức độ hoàn thành: toàn bộ kiểm thử đã đạt hay chưa và nội dung đã đáp ứng đầy đủ đặc tả hay chưa | AI báo thật: chưa chạy được Sanitizer (MinGW thiếu `libasan`), chưa có `CMake`, `DateTime`/`LicensePlate` dùng tạm | Ghi nhận giới hạn; Sanitizer được chạy lại ngày 2026-12-20 bằng clang |
| 3 | Yêu cầu khắc phục lỗi vi phạm bất biến trong chức năng gia hạn thẻ tháng | AI tự rà mã của mình, phát hiện `renewPass` có thể làm một biển số có 2 thẻ còn hạn; viết bản sửa và test tạm; commit `ed4d20e` | Bản sửa nằm trong bản clone tạm đã xóa nên mất; ngày 2026-12-20 sửa lại trên `TranHoangPho` kèm test khóa lỗi `registry_gia_han_khong_tao_hai_the_cung_bien_so` (xem `debug_pho.md` mục #4) |
| 4 | Yêu cầu thử tích hợp phần của Pho với phần của Phong để đánh giá khả năng vận hành chung của hệ thống | AI tạo nhánh tích hợp **chỉ ở máy**, gộp `TranHoangPho` + `TranNguyenPhong_`; xung đột duy nhất ở `tests/test_main.cpp`; kết quả 222 checks, 0 failures | Không push nhánh tích hợp. Kết luận: phần Quý/Huy chưa có nên `ParkingLot` chưa chạy được luồng vào/ra |
| 5 | Phát hiện nhánh bị hợp nhất vào `main` ngoài dự kiến, yêu cầu khôi phục `main` về trạng thái trước khi hợp nhất | AI xác định PR #3 đã bị merge, đưa `main` về `8e7587d` bằng `--force-with-lease`, kiểm lại bằng cách hỏi GitHub | Pho yêu cầu thao tác này; ghi vào `debug_pho.md` mục #7 như bài học quy trình |
| 6 | Yêu cầu chọn lọc nội dung theo phân công, soạn lại README cho `main` và biên soạn hướng dẫn Git theo từng bước cho các thành viên chưa quen công cụ | AI soạn README theo phân công thành viên, giải thích `CMakeLists.txt`, hướng dẫn clone/tạo nhánh/push | Pho quyết định lấy README trong repo làm chuẩn (bản Pho tải lên là bản cũ); `README.md` và `Readme_YC3.md` còn dùng trong repo |

## AI-audit (Pho) — lỗi bất biến của mã do AI viết

- **Phát hiện**: bất biến "mỗi biển số có tối đa một thẻ tháng còn hiệu lực" được `registerPass` giữ nhưng `renewPass` (do AI viết) làm thủng. Ca test AI viết lúc đầu (`registry_gia_han`) chỉ kiểm gia hạn đơn giản nên không bắt được.
- **Cách phát hiện**: AI rà lại chính mã của mình khi được hỏi "đã pass hết tất cả test chưa", dựng kịch bản `MP-0001` hết hạn → đăng ký `MP-0002` → gia hạn `MP-0001`.
- **Sai lệch thứ hai**: test tạm của `ZoneOccupancyMonitor` có kỳ vọng sai (báo lặp) trong khi mã đúng — AI đã nhầm ở test chứ không ở mã (xem `debug_pho.md` mục #6).
- **Bài học**: test do AI viết cho mã của AI dễ cùng bỏ sót một giả định. Với mỗi bất biến "toàn cục" (theo biển số, theo phân khu) phải có ít nhất một ca test đi qua *mọi* đường thay đổi trạng thái (đăng ký, gia hạn, báo mất, khôi phục).
- **Đã xử lý (2026-12-20)**: sửa `renewPass` và thêm ca test đi qua đường gia hạn; test trượt khi bỏ bản sửa, đạt khi có bản sửa.

## Diễn giải `Zone` (YC4)

*Bản nháp do AI soạn theo kịch bản của Pho; đối chiếu với `src/domain/entity/Zone.h/.cpp`.*

`Zone` là thực thể (entity) biểu diễn một phân khu đỗ xe, bị cấm sao chép vì mỗi phân khu là một đối tượng có danh tính duy nhất trong bãi. Lớp giữ một cam kết (invariant): `capacity > 0`, `0 <= occupied <= capacity` và `0 < nearFullThreshold < capacity`. Cam kết được thiết lập ở constructor, không có setter, và mọi thao tác hoặc giữ nguyên cam kết hoặc ném `DomainError` mà không đổi trạng thái (đảm bảo mạnh).

| Phương thức | Vai trò | Khi vi phạm |
| :-- | :-- | :-- |
| constructor | Kiểm tra ba tham số theo cam kết rồi mới gán | Ném `DomainError` |
| `available()` | Số chỗ trống = `capacity - occupied` | — |
| `level()` | `Full` nếu hết chỗ; `NearFull` nếu số chỗ trống không vượt ngưỡng; ngược lại `Normal` | — |
| `occupy()` | Tăng số xe đang đỗ thêm 1 | Ném nếu đã đầy |
| `release()` | Giảm số xe đang đỗ đi 1 | Ném nếu không có xe |
| `changeCapacity` / `changeThreshold` | Đổi một giá trị, thực chất gọi `reconfigure` | Ném nếu sức chứa nhỏ hơn số xe đang đỗ hoặc không còn lớn hơn ngưỡng |
| `reconfigure` | Đổi đồng thời sức chứa và ngưỡng, kiểm tra cả hai trước khi gán | Ném thì không đổi gì |
| `restoreState` | Khôi phục cả ba giá trị từ bản chụp sau khi kiểm tra đủ cam kết | Ném thì không đổi gì |

Lý do thiết kế: việc kiểm tra tập trung trong một hàm dùng chung (`requireValid`) giúp mọi đường vào (constructor, đổi cấu hình, khôi phục) cùng chịu một bộ luật. `Zone` không tự gửi thông báo; việc quan sát mức lấp đầy thuộc `ZoneOccupancyMonitor` để tách trách nhiệm. So sánh `Zone` theo tham chiếu (không theo giá trị) vì đây là thực thể; bản C# tuân theo cùng quy ước.

## Diễn giải các lớp chính của Pho

*Bản soạn theo kịch bản D3; Pho đối chiếu với mã nguồn.*

- **`TicketCardPool` (MC2)**: kho thẻ lượt với ba trạng thái `Available`, `InUse`, `Invalidated`. Cấp thẻ lấy mã sẵn dùng đầu tiên; trả thẻ đưa về `Available`; thẻ bị vô hiệu hóa (mất) không bao giờ quay lại kho. `restoreStates` nhận trạng thái từ bản chụp, kiểm tra đúng tập mã và không trùng rồi mới thay thế.
- **`MonthlyPass` (MC2)**: thẻ tháng có mã, biển số, thời hạn kết thúc đúng 23:59:59 và trạng thái hoạt động/khóa. Thẻ bị khóa là trạng thái cuối, không gia hạn được.
- **`MonthlyPassRegistry` (MC2)**: sổ đăng ký thẻ tháng, bảo đảm mỗi biển số chỉ có một thẻ còn hiệu lực. Các hàm `checkRegistrable`, `checkRenewable`, `checkLostReportable` kiểm tra trước (không đổi trạng thái) để `ParkingLot` ghi sự kiện ra tệp trước khi thay đổi bộ nhớ; `restorePass` dùng khi nạp bản chụp.
- **`OccupancyAlert` và `ZoneOccupancyMonitor` (YC4)**: monitor quan sát phân khu, chỉ phát cảnh báo khi mức lấp đầy đổi sang trạng thái mới (không báo lặp); lỗi của `INotifier` bị cô lập nên không chặn nghiệp vụ. Monitor phải được khai báo sau các `Zone` để bị hủy trước.
- **`LifetimeTrace` (MC2)**: công cụ ghi vết tạo/hủy đối tượng, dùng để chứng minh thứ tự hủy an toàn (`passes_` trước `sessions_`, `zones_` trước `monitor_`).
- **Ghép vào `ParkingLot`**: mỗi thao tác ghi theo sáu bước: kiểm tra, chuẩn bị sự kiện, ghi tệp (ném thì dừng ở đây), cập nhật bộ nhớ, thông báo, lưu bản chụp.

---

*Tổng hợp và biên tập lại bởi Claude (Claude Sonnet 5.5, Claude Code) theo yêu cầu của Trần Hoàng Pho, ngày 2026-12-22. Nội dung các mục được giữ nguyên ý nghĩa, chỉ chỉnh lại cách diễn đạt.*
