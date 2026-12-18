# SecurityPattern — Hệ thống khóa màn hình Pattern Lock trên STM32F429I-DISC1 & TouchGFX

![MCU](https://img.shields.io/badge/MCU-STM32F429ZIT6-blue)
![Board](https://img.shields.io/badge/Board-STM32F429I--DISC1-03234B)
![GUI](https://img.shields.io/badge/GUI-TouchGFX%204.27.0-00A8E8)
![RTOS](https://img.shields.io/badge/RTOS-FreeRTOS%20CMSIS--RTOS2-green)
![IDE](https://img.shields.io/badge/IDE-STM32CubeIDE-orange)

Ứng dụng mở khóa màn hình bằng mẫu hình (**Pattern Lock 3×3** giống trên điện thoại) chạy trên kit **STM32F429I-DISC1** sử dụng **TouchGFX**, hỗ trợ đầy đủ 3 chức năng cốt lõi: **Đăng ký (Register & Confirm)**, **Kiểm tra (Verify & Lockout)** và **Lưu trữ vĩnh viễn trên Flash nội (Persistent Flash Storage)**.

---

## Tính năng chính

- **Lưới 9 điểm 3×3 chuẩn Android**:
  - Yêu cầu tối thiểu **4 điểm**, tối đa **9 điểm**, không trùng lặp.
  - Tự động nối điểm trung gian khi vuốt qua điểm giữa (8 cặp 2 chiều: `0↔2`, `3↔5`, `6↔8`, `0↔6`, `1↔7`, `2↔8`, `0↔8`, `2↔6`) và không dính nhầm điểm khi kéo đường chéo chữ L (`0→5`, `0→7`, ...).
  - Tối ưu riêng cho màn hình cảm ứng điện trở **STMPE811**: phân tách bán kính bắt điểm (`R_hit_press = 24 px`, `R_hit_drag = 18 px`) và chống đứt nét thoáng qua (**70 ms** micro-drop debounce).
- **Đăng ký & Xác nhận pattern**:
  - Lần khởi động đầu tiên (Flash trống hoặc lỗi CRC) tự động vào chế độ đăng ký `REGISTER NEW`.
  - Nhấn giữ nút **USER (B1 - `PA0`)** liên tục **3 giây** ở bất kỳ trạng thái nào để vào chế độ đăng ký mẫu mới (hiển thị thanh tiến trình trên màn hình + nhấp nháy LED xanh `LD3`).
  - Yêu cầu vẽ xác nhận 2 lần khớp nhau trước khi ghi xuống Flash; có nút `CANCEL` để hủy khi đã có pattern cũ.
- **Kiểm tra & Bảo vệ chống thử sai**:
  - Nhập đúng: hiển thị `UNLOCKED!` (xanh lá) + bật LED `LD3` (`PG13`), đếm ngược và **tự động khóa lại sau 5 giây**.
  - Nhập sai: báo lỗi đỏ + bật LED `LD4` (`PG14`); nhập sai **5 lần liên tiếp** sẽ tạm khóa đếm ngược **15 giây** (`LOCKED OUT`).
- **Lưu trữ vĩnh viễn trên Flash nội (`FLASH_SECTOR_23`)**:
  - Dành riêng 128 KB cuối cùng tại Bank 2 (`0x081E0000` – `0x081FFFFF`) trong linker script `STM32F429XX_FLASH.ld`.
  - Cơ chế ghi nối tiếp (**append-only 4.096 slot × 32 byte**) giúp ghi tức thời **< 1 ms** không gây đơ màn hình TouchGFX, kèm **Software CRC32** (không xung đột Hardware CRC của TouchGFX), **atomic commit** (ghi `magic` sau cùng) và kiểm tra all-erased đủ 32 byte chống **torn-write** khi mất điện đột ngột.

---

## Phần cứng & Ngoại vi sử dụng

| Thành phần | Chi tiết trên STM32F429I-DISC1 |
|---|---|
| **Vi điều khiển** | STM32F429ZIT6 (ARM Cortex-M4F, 180 MHz, 2 MB Flash Dual-Bank, 256 KB RAM, HSE 8 MHz) |
| **Màn hình LCD** | TFT 2.4" 240×320 RGB565 (ILI9341 qua `SPI5` + `LTDC`, framebuffer trên 8 MB `FMC SDRAM` tại `0xD0000000`, tăng tốc `DMA2D`) |
| **Cảm ứng** | Cảm ứng điện trở STMPE811 qua `I2C3` |
| **Nút nhấn đăng ký (3s)** | Nút **USER B1** (màu xanh dương) — `PA0` (Input, No-Pull, Active HIGH) |
| **LED phản hồi** | `LD3` (Green) — `PG13` (Unlock / Saved / Đang giữ nút 3s)<br>`LD4` (Red) — `PG14` (Sai pattern / Đang Lockout 15s) |

---

## Kiến trúc hệ thống & Máy trạng thái

### Kiến trúc phân lớp (Decoupled Architecture)

```mermaid
flowchart TD
    subgraph UI["TouchGFX Layer (C++ / MVP - 240x320 Dark Mode)"]
        W["PatternLockWidget\n(Lưới 3x3 Circle+Line, 70ms drop debounce)"]
        V["Screen1View\n(Title, Subtitle/Countdown, PA0 Bar, Cancel)"]
        P["Screen1Presenter"]
        M["Model (tick ~60Hz, HAL_GetTick)"]
        W <--> V <--> P <--> M
    end

    subgraph Core["Application Logic Layer (Pure C - Host Unit Testable)"]
        PL["pattern_logic.c/.h"]
        SM["pattern_fsm.c/.h"]
    end

    subgraph HAL["Hardware Service Layer (STM32F429 HAL)"]
        FS["pattern_storage.c/.h\n(Flash Sector 23 + SW CRC32)"]
        BTN["button_handler.c/.h\n(PA0 debounce + 3s hold)"]
        LED["led_status.c/.h\n(LD3 PG13, LD4 PG14)"]
    end

    M --> SM
    M --> BTN
    SM --> PL
    SM --> FS
    SM --> LED
```

### Sơ đồ trạng thái (FSM)

```mermaid
stateDiagram-v2
    [*] --> Init: Power On / Reset
    Init --> REGISTER_DRAW: Flash trống / lỗi CRC
    Init --> LOCKED: Đọc được Pattern hợp lệ

    LOCKED --> UNLOCKED: Pattern đúng
    LOCKED --> LOCKED: Pattern sai (< 5 lần)
    LOCKED --> LOCKOUT: Pattern sai lần thứ 5

    UNLOCKED --> LOCKED: Tự khóa sau 5 giây
    LOCKOUT --> LOCKED: Hết đếm ngược 15 giây

    LOCKED --> REGISTER_DRAW: Giữ PA0 >= 3s
    UNLOCKED --> REGISTER_DRAW: Giữ PA0 >= 3s
    LOCKOUT --> REGISTER_DRAW: Giữ PA0 >= 3s

    REGISTER_DRAW --> REGISTER_CONFIRM: Vẽ hợp lệ (>= 4 điểm)
    REGISTER_DRAW --> LOCKED: Nhấn CANCEL (nếu đã có pattern cũ)

    REGISTER_CONFIRM --> REGISTER_SAVED: Khớp lần 1 -> Lưu Flash
    REGISTER_CONFIRM --> REGISTER_DRAW: Không khớp / Giữ PA0 >= 3s
    REGISTER_CONFIRM --> LOCKED: Nhấn CANCEL (nếu đã có pattern cũ)

    REGISTER_SAVED --> LOCKED: Sau 2 giây
    REGISTER_SAVED --> REGISTER_DRAW: Giữ PA0 >= 3s
```

---

## Bản đồ bộ nhớ Flash & Cấu trúc bản ghi

Trong `STM32F429XX_FLASH.ld`, 128 KB cuối cùng (`FLASH_SECTOR_23`) được tách khỏi vùng code/assets:

```text
0x08000000 ┌────────────────────────────────────┐
           │  FLASH (1920 KB - Sectors 0..22)   │  Code, TouchGFX assets, fonts
0x081E0000 ├────────────────────────────────────┤
           │  FLASH_STORAGE (128 KB - Sector 23)│  4.096 slots × 32 bytes (append-only)
0x08200000 └────────────────────────────────────┘
```

Mỗi slot lưu trữ (`PatternFlashRecord_t`) dài đúng **32 byte** (aligned 4):
- `magic` (`0x50415454` = `"PATT"`, ghi sau cùng để đảm bảo atomic commit)
- `version` (`1`), `length` (`4..9`), `dots[9]` (`0..8`), `sequence` (tăng dần), `crc32` (Software CRC32 IEEE 802.3 của 28 byte đầu)

---

## Cấu trúc thư mục

```text
SecurityPattern/
├── Core/
│   ├── Inc/
│   │   ├── main.h                  # Định nghĩa chân USER_BTN (PA0), LD3 (PG13), LD4 (PG14)
│   │   ├── pattern_logic.h         # Thuật toán lưới 3x3 & điểm trung gian
│   │   ├── pattern_fsm.h           # Máy trạng thái (Unlock 5s, Lockout 15s, Register)
│   │   ├── pattern_storage.h       # Lưu trữ Flash Sector 23 & Software CRC32
│   │   ├── button_handler.h        # Chống dội phím & nhấn giữ 3 giây (one-shot)
│   │   └── led_status.h            # Điều khiển LED LD3/LD4
│   └── Src/                        # File triển khai tương ứng + main.c
├── TouchGFX/
│   ├── SecurityPattern.touchgfx    # Project TouchGFX Designer 4.27.0
│   ├── assets/texts/texts.xml      # Định nghĩa T_TITLE, T_SUBTITLE, T_CANCEL & wildcard ASCII
│   └── gui/
│       ├── include/gui/
│       │   ├── common/PatternLockWidget.hpp
│       │   ├── model/Model.hpp, ModelListener.hpp
│       │   └── screen1_screen/Screen1Presenter.hpp, Screen1View.hpp
│       └── src/                    # File triển khai MVP & PatternLockWidget
├── STM32CubeIDE/                   # Project STM32CubeIDE (.project, .cproject)
├── Tests/
│   └── test_pattern.c              # Bộ Host Unit Tests chạy trực tiếp trên PC
├── STM32F429XX_FLASH.ld            # Linker script tách vùng FLASH_STORAGE 128 KB
├── IMPLEMENTATION_PLAN.md          # Tài liệu thiết kế kỹ thuật chi tiết
└── readme.md
```

---

## Hướng dẫn Build, Nạp & Kiểm thử

### 1. Build & Nạp lên kit bằng STM32CubeIDE
1. Mở **STM32CubeIDE** → chọn **File → Import... → General → Existing Projects into Workspace**.
2. Chọn đúng thư mục con **`STM32CubeIDE`** trong repo này (không tích *Copy projects into workspace*) → **Finish**.
3. Bấm **Project → Build Project (`Ctrl+B`)**.
4. Kết nối kit **STM32F429I-DISC1** qua cổng USB ST-LINK → bấm **Run** hoặc **Debug** để nạp firmware.

> **Lưu ý khi chỉnh sửa UI trong TouchGFX Designer**: Nếu mở `TouchGFX/SecurityPattern.touchgfx` và bấm **Generate Code (`F4`)**, cần kiểm tra lại `STM32CubeIDE/.project` còn đủ các `<link>` tới 5 file `Core/Src/pattern_*.c`, `button_handler.c`, `led_status.c` và `PatternLockWidget.cpp`.

### 2. Chạy Host Unit Tests trên PC (không cần phần cứng)
Yêu cầu trình biên dịch `gcc` (MinGW-w64 trên Windows hoặc GCC trên Linux/macOS):

```bash
gcc -Wall -Wextra -Werror -std=c11 -DHOST_TEST -I Core/Inc \
    Core/Src/pattern_logic.c \
    Core/Src/pattern_fsm.c \
    Core/Src/button_handler.c \
    Core/Src/pattern_storage.c \
    Core/Src/led_status.c \
    Tests/test_pattern.c \
    -o Tests/test_pattern
./Tests/test_pattern
```

Kết quả mong đợi:
```text
[PASS] test_pattern_logic
[PASS] test_pattern_fsm
[PASS] test_button_handler
[PASS] test_storage_and_torn_write
ALL HOST UNIT TESTS PASSED!
```

---

## Hướng dẫn sử dụng nhanh trên kit

1. **Khởi động lần đầu (Flash trống)**: Màn hình tự vào `REGISTER NEW` → vuốt vẽ mẫu từ 4–9 điểm → vẽ lại lần 2 ở màn hình `CONFIRM PATTERN` → hiện `PATTERN SAVED!` và tự chuyển sang trạng thái khóa (`DRAW PATTERN`) sau 2 giây.
2. **Mở khóa**: Vuốt đúng mẫu đã lưu → màn hình xanh `UNLOCKED!`, LED `LD3` sáng, đếm ngược và tự khóa lại sau 5 giây.
3. **Chống thử sai**: Nhập sai 5 lần liên tiếp → màn hình đỏ `LOCKED OUT`, LED `LD4` nhấp nháy, đếm ngược 15 giây mới cho nhập lại.
4. **Đổi pattern mới**: Nhấn giữ nút xanh **USER (`PA0`)** đủ 3 giây (thanh progress chạy đầy) → vào `REGISTER NEW` để đăng ký mẫu mới (hoặc bấm `CANCEL` để hủy).
5. **Kiểm tra lưu trữ vĩnh viễn**: Nhấn nút đen **RESET (B2)** hoặc rút nguồn cắm lại → thiết bị đọc lại pattern mới nhất từ Flash Sector 23 và giữ nguyên mẫu đã đăng ký.
