# Báo cáo D5 — Kiểm thử và bằng chứng an toàn (Trần Hoàng Pho)

> Số liệu chạy ngày 2026-12-21 trên **bản gộp đủ bốn thành viên** (đang ở máy của Pho, chưa đưa lên GitHub).
> Máy: Windows 11, g++ (MSYS2 ucrt64), clang 22.1.8 (MSYS2 clang64), .NET SDK 8.

## 1. Cách chạy lại

```powershell
powershell -ExecutionPolicy Bypass -File tools\check_all.ps1
```

## 2. Kết quả

| Kiểm tra | Kết quả |
| :--- | :--- |
| Build `g++ -std=c++17 -Wall -Wextra -Wpedantic` | đạt |
| Test C++ | 654 checks, 0 lỗi |
| Rò rỉ heap (`tools/leak_check.cpp`) | 0 khối chưa giải phóng; `--selftest` bắt được 1 khối cố ý |
| ASan + UBSan (`-fno-sanitize-recover=undefined`) | 654 checks, 0 lỗi, không có báo cáo sanitizer |
| `dotnet test port_csharp/Parking.Translation.Tests` | 15 ca đạt |

## 3. Phạm vi test

| Tệp | Số ca | Nội dung |
| :--- | :--- | :--- |
| `test_pho_yc4.cpp` | 9 | `Zone`, `OccupancyAlert`, `ZoneOccupancyMonitor` (YC4) |
| `test_pho_mc2.cpp` | 15 | `TicketCardPool`, `MonthlyPass`, `MonthlyPassRegistry`, lifetime log (MC2) |
| `test_pho_lot.cpp` | 10 | Phần của Pho trong `ParkingLot`: thẻ tháng, phân khu, điều tiết, lưu/nạp, ca lỗi |
| `test_flow.cpp` | 15 | Tích hợp cả bốn phần theo các trường hợp biên D3 §9 |

`test_flow.cpp` theo mốc đóng cổng của README (22:00:00 vẫn nhận xe); D3 đang ghi khác và sẽ sửa sau.

## 4. Lifetime log (MC2)

Kịch bản theo D3 §4.4, chạy qua `ParkingLot` thật với fake, biên dịch bằng ASan+UBSan, mã thoát 0. Dòng `event` là nội dung ghi vào nhật ký sự kiện.

```text
[CREATE] MonthlyPass code=MP-0001
[CREATE] MonthlyPass code=MP-0002
[LOCK  ] MonthlyPass code=MP-0001 status=Locked
TONG THU LUC RA: 54000
event  2026-12-16 21:55:00|PASS_REGISTER|59X1-12345|50000
event  2026-12-16 21:55:00|ENTRY|1|MP-0001
event  2026-12-16 21:55:00|HOLD|1
event  2026-12-16 21:55:00|PASS_LOST|MP-0001|70000
event  2026-12-16 21:55:00|LIFT_HOLD|1
event  2026-12-16 22:10:00|EXIT|1|2|54000
--- het scope: ParkingLot bi huy ---
[DESTROY] MonthlyPass code=MP-0001
[DESTROY] MonthlyPass code=MP-0002
```

- Thẻ cũ chỉ bị khóa, không bị xóa, nên cách tính tiền của lượt đang gửi vẫn quan sát được thẻ an toàn.
- Lúc ra thu 4.000đ tiền gửi và 50.000đ qua đêm; phạt mất thẻ đã thu lúc báo mất (70.000đ) nên không thu lần hai.
- `passes_` khai báo trước `sessions_` trong `ParkingLot`, nên lượt gửi bị hủy trước thẻ tháng. Log hiện chỉ ghi vòng đời `MonthlyPass`; thứ tự này được bảo đảm bởi thứ tự khai báo, chưa có dòng log riêng cho `ParkingSession`.

## 5. Giới hạn

- Kiểm rò rỉ đếm cấp phát qua `new`/`delete`; không bắt `malloc` hoặc tệp chưa đóng, và không chỉ ra dòng gây rò. Đây không phải LeakSanitizer (không hỗ trợ trên Windows).
- Nhật ký sự cố nằm ở `docs/debug_pho.md`.
