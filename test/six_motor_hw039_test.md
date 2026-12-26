# Test phần cứng sáu driver HW-039

## Phạm vi và mapping cần xác nhận

Tài liệu này là test specification cho firmware điều khiển sáu driver HW-039
(BTS7960). Mapping enable dưới đây là yêu cầu thay thế sơ đồ `X6B.pdf`, trong đó
hai enable từng được nối chung.

| Tín hiệu | MCU | Kết nối |
| --- | --- | --- |
| `R_EN_ALL` | `PD0` | Nối đến `R_EN` của cả sáu HW-039 |
| `L_EN_ALL` | `PC12` | Nối đến `L_EN` của cả sáu HW-039 |
| `D<n>_RPWM` | Theo mapping firmware | `RPWM` của HW-039 số `n` |
| `D<n>_LPWM` | Theo mapping firmware | `LPWM` của HW-039 số `n` |

`R_IS` và `L_IS` là ngõ ra đo dòng; không nối xuống GND. Nếu không dùng giám
sát dòng, để hai chân này hở.

## Invariant bắt buộc trước khi cấp nguồn motor

1. Ngay sau reset, `PD0` và `PC12` phải output-low.
2. Tất cả mười hai ngõ `D1..D6_RPWM/LPWM` phải ở mức low hoặc duty 0%.
3. Chỉ được bật `R_EN_ALL` và `L_EN_ALL` sau khi hoàn thành hai điều kiện trên.
4. Với từng motor, tại mọi thời điểm chỉ một trong `D<n>_RPWM` và
   `D<n>_LPWM` được phép có duty khác 0%.
5. Khi đảo chiều: đưa cả hai PWM của motor đó về 0%, chờ thời gian dead-time
   do Main xác định, rồi mới đặt PWM ở phía chiều mới.

## Trình tự kiểm tra

Thực hiện lần lượt M1 đến M6. Chỉ gắn một motor tại một thời điểm trong lần
chạy đầu tiên. Dùng nguồn motor có giới hạn dòng phù hợp với motor; nối chung
logic GND của STM32 với GND của từng HW-039.

1. Nạp firmware khi nguồn motor đang tắt. Xác nhận lệnh flash trả về `verified`
   và MCU reset thành công.
2. Bật logic 5 V, chưa bật nguồn motor. Đo `PD0=0 V`, `PC12=0 V`, tất cả PWM
   bằng 0 V/duty 0%.
3. Bật nguồn motor đã giới hạn dòng. Firmware vẫn không được làm motor chuyển
   động trước lệnh test.
4. Với motor `n`, bật `R_EN_ALL=1` và `L_EN_ALL=1`; đặt
   `D<n>_RPWM` ở duty thấp, `D<n>_LPWM=0`. Ghi chiều quay thực tế.
5. Đưa cả hai PWM của motor `n` về 0%, chờ dead-time, rồi đặt
   `D<n>_LPWM` ở duty thấp, `D<n>_RPWM=0`. Xác nhận chiều quay đảo lại.
6. Lặp lại bước 4-5 cho motor tiếp theo. Trong suốt quá trình, năm motor còn
   lại phải có cả hai PWM bằng 0%.
7. Kết thúc: đưa toàn bộ PWM về 0% rồi đặt `PD0=0`, `PC12=0`; tắt nguồn motor.

## Tiêu chí PASS

- Sáu motor đáp ứng từng cặp PWM riêng và không có motor ngoài mục tiêu quay.
- Không có thời điểm nào `RPWM` và `LPWM` của cùng driver cùng có duty khác 0%.
- Reset hoặc lỗi firmware đưa `PD0`, `PC12` và toàn bộ PWM về trạng thái an toàn.
- Flash được xác minh trên đúng STM32H723ZGT6 qua probe đã nhận diện.

## Dữ liệu cần ghi vào `test-report.md`

- Hash/patch firmware đã nạp, công cụ và lệnh flash, serial/loại probe.
- Điện áp nguồn motor, giới hạn dòng, motor đã gắn và kết quả theo M1..M6.
- Mức đo lúc khởi động của `PD0`, `PC12` và các PWM.
- Bất kỳ quá dòng, reset, đảo chiều sai hoặc motor không ngoài dự kiến.
