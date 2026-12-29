# STM32H723 Robot Car

Firmware bare-metal cho xe robot dùng board **FK723M1-ZGT6** với MCU
**STM32H723ZGT6** (Cortex-M7, 1 MiB Flash).

Mục tiêu dài hạn là một nền tảng xe có điều khiển động cơ, phản hồi encoder Hall,
IMU và tay cầm điều khiển từ xa. Phiên bản hiện tại tập trung xác thực phần cứng
động cơ: sáu driver HW-039/BTS7960, PWM phần cứng và thu thập encoder quadrature.

> [!WARNING]
> Firmware hiện tại tự kích hoạt sáu motor sau reset. Chỉ flash khi xe được kê
> an toàn, nguồn motor có giới hạn dòng và biết rõ mapping dây. Không cấp nguồn
> motor từ ST-LINK hoặc chân 5 V của board.

## Phần cứng hiện hỗ trợ

- Board FK723M1-ZGT6 / STM32H723ZGT6.
- Sáu driver HW-039 (BTS7960), điều khiển một chiều bằng PWM 20 kHz.
- Encoder Hall quadrature hai kênh cho mỗi motor; các bộ đếm được giữ trong RAM
  và có thể đọc qua SWD.
- ST-LINK V2 qua SWD (`PA13` SWDIO, `PA14` SWCLK, GND).

Thông số motor, chiều quay và mapping chân cụ thể đang được xác thực. Xem
[`test/six_motor_hw039_test.md`](test/six_motor_hw039_test.md) trước khi nối hoặc
cấp nguồn motor.

## Cấu trúc

```text
src/       Firmware và startup
linker/    Linker script cho STM32H723ZGT6
cmake/     Toolchain GNU Arm
tools/     Công cụ hỗ trợ build/flash
test/      Kiểm tra tĩnh và test specification phần cứng
docs/      Quy trình phối hợp Codex
prompts/   Prompt cho chat Main và Test
```

## Build

Yêu cầu: CMake, Make và GNU Arm Embedded Toolchain (`arm-none-eabi-gcc`).

```sh
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi-gcc.cmake
cmake --build build
```

Artefact sau build:

- `build/fk723m1_blink.elf` — debug/flash ELF
- `build/fk723m1_blink.hex` — Intel HEX
- `build/fk723m1_blink.bin` — raw binary

## Nạp firmware

Chỉ thực hiện khi đã kiểm tra an toàn nguồn motor. Dùng ST-LINK qua SWD:

```sh
openocd -f interface/stlink.cfg -f target/stm32h7x.cfg \
  -c "program build/fk723m1_blink.elf verify reset exit"
```

`tools/set_pwm_duty.sh <1..99>` thay duty PWM, build lại và tự flash. Công cụ này
thay đổi source và chỉ dùng trong phiên hiệu chỉnh có kiểm soát.

### Ghi encoder trên Windows

Khi firmware đang chạy và ST-LINK được nối, mở PowerShell tại thư mục dự án rồi
chạy:

```powershell
.\tools\read_encoder_log.ps1 -OutputCsv .\logs\encoder.csv -IntervalMs 500
```

Script chỉ đọc ba mảng encoder qua OpenOCD, không flash và không điều khiển motor.
Nhấn `Ctrl+C` để dừng; file CSV có `Count`, `Transitions` và `Peak` cho cả sáu
motor. Có thể giới hạn thời gian, ví dụ `-DurationSeconds 20`.

## Quy trình phát triển

Mọi chat Codex phải đọc [`AGENTS.md`](AGENTS.md) trước, sau đó đọc toàn bộ
[`docs/CODEX_WORKFLOW.md`](docs/CODEX_WORKFLOW.md). Quy trình yêu cầu Main bàn
giao hash/patch bất biến, Test xác minh độc lập và chỉ merge sau báo cáo `PASS`.

- [Prompt Main](prompts/main_chat.md)
- [Prompt Test](prompts/test_chat.md)

## Trạng thái

- [x] Build cross-compile bare-metal cho STM32H723ZGT6.
- [x] PWM phần cứng và probe encoder cho sáu motor.
- [ ] Xác minh phần cứng độc lập cho mapping sáu driver.
- [ ] Driver điều khiển tốc độ/chiều an toàn và PID encoder.
- [ ] Tích hợp IMU.
- [ ] Giao thức tay cầm điều khiển từ xa và fail-safe.
