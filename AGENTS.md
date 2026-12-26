# Ghi chú vận hành

## Quy trình Codex bắt buộc

Trước **bất kỳ** thao tác đọc sâu, sửa file, build, test hoặc flash nào, mọi chat
Codex làm việc trong workspace này phải đọc toàn bộ
[`docs/CODEX_WORKFLOW.md`](docs/CODEX_WORKFLOW.md). Điều này đặc biệt bắt buộc
với chat có vai trò Test. File này quy định quyền sở hữu file, bàn giao, kết quả
test và điều kiện merge.

## Firmware FK723M1-ZGT6

- Board FK723M1-ZGT6 dùng MCU STM32H723ZGT6 (Cortex-M7, 1 MiB Flash).
- Build firmware bằng `cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi-gcc.cmake` rồi `cmake --build build`.
- Không flash khi chưa có yêu cầu rõ ràng và chưa xác nhận đúng probe/thiết bị.
- LED người dùng nối PG7, active-low.
