# Quy tắc phối hợp Main–Test cho Codex

## Bắt đầu phiên

1. Mọi chat phải đọc `AGENTS.md`, sau đó đọc **toàn bộ file này** trước mọi thao
   tác khác. Không có ngoại lệ cho chat Test.
2. Chat phải tự nêu vai trò `Main` hoặc `Test`. Nếu không được chỉ định, hỏi người
   dùng; không vừa phát triển vừa tự phê duyệt kết quả test.
3. Không flash firmware hoặc cấp nguồn motor khi người dùng chưa cho phép rõ ràng.

## Quyền sở hữu

| Vai trò | Được sửa | Không được sửa |
| --- | --- | --- |
| Main | `src/`, `linker/`, `cmake/`, `CMakeLists.txt`, `README.md`, `AGENTS.md` khi cần | `test/`, `test-report.md` của Test |
| Test | `test/`, script test, `test-report.md`, hướng dẫn test trong `README.md` | Source production, linker, CMake và cấu hình phần cứng |

Không sửa chồng file do vai trò còn lại sở hữu. Khi cần thay đổi ngoài quyền, ghi
yêu cầu trong handoff để vai trò sở hữu thực hiện.

## Vòng đời thay đổi

1. Main khảo sát, triển khai một thay đổi có phạm vi rõ ràng và build cục bộ.
2. Main bàn giao bằng một commit/hash bất biến. Nếu Git chưa khả dụng, bàn giao
   bằng danh sách file và bản patch bất biến; **không gọi đó là merge**.
3. Handoff phải có: mục tiêu, hash/patch, file thay đổi, mapping chân, hành vi mong
   đợi, lệnh build/test, và rủi ro phần cứng.
4. Test checkout đúng hash hoặc áp đúng patch, build sạch, chạy các kiểm tra khả
   dụng và ghi `test-report.md`.
5. Test chỉ trả một trạng thái: `PASS`, `FAIL`, hoặc `BLOCKED` cùng bằng chứng.
6. Khi `FAIL`/`BLOCKED`, Main sửa ở thay đổi mới và lặp lại từ bước 2. Test không
   sửa hộ source production.

## Điều kiện merge

Chỉ Main hoặc người dùng được merge. Main chỉ được merge khi tất cả điều kiện sau
đúng:

- `test-report.md` ứng với chính xác hash/patch chuẩn bị merge và có trạng thái
  `PASS`.
- Build sạch của hash/patch đó thành công:

  ```sh
  cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi-gcc.cmake
  cmake --build build
  ```

- Không có thay đổi chưa bàn giao trong file production.
- Không có rủi ro phần cứng chưa được chấp nhận ghi là `PASS`; các kiểm tra không
  thực hiện phải được ghi `BLOCKED` hoặc rủi ro còn lại.

Không merge `build/`, `*.elf`, `*.bin`, `*.hex`, `*.map` hoặc artefact sinh ra.
Không tự giải quyết conflict bằng cách bỏ code/test; Main phải mô tả resolution và
chạy lại build, sau đó Test phải test lại hash sau resolution.

## Kiểm tra tối thiểu cho firmware

- Build sạch không lỗi và không warning mới.
- Kiểm tra ELF có vector table tại `0x08000000` và kích thước Flash/RAM hợp lý.
- Với thay đổi motor: kiểm tra tĩnh `RPWM`/`LPWM` không cùng xuất PWM; `R_EN` và
  `L_EN` được xử lý rõ; không điều khiển motor trước khi khởi tạo an toàn.
- Với encoder: kiểm tra mapping hai kênh Hall, mức logic 3.3 V và hành vi khi mất
  xung nếu thay đổi đó liên quan.
- Flash/quan sát motor chỉ là kiểm tra bổ sung và chỉ được chạy khi người dùng cho
  phép. Ghi lệnh, điện áp target, kết quả verify và quan sát vào báo cáo.

## Mẫu handoff Main → Test

```text
Vai trò: Main
Thay đổi: <mục tiêu>
Hash hoặc patch: <giá trị bất biến>
Files: <danh sách>
Hành vi mong đợi: <mô tả>
Mapping chân: <mô tả hoặc không đổi>
Lệnh build/test: <lệnh>
Rủi ro/kiểm tra cần phần cứng: <mô tả>
```

## Mẫu kết quả Test → Main

```text
Vai trò: Test
Hash hoặc patch đã test: <giá trị bất biến>
Trạng thái: PASS | FAIL | BLOCKED
Lệnh đã chạy và kết quả: <mô tả>
Bằng chứng: <log/test-report.md>
Rủi ro còn lại: <mô tả hoặc không có>
```
