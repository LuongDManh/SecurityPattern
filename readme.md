# SECURITY PATTERN - Khóa mở bằng Pattern trên STM32F429 + TouchGFX

## 1. GIỚI THIỆU

### Đề bài
Xây dựng hệ thống khóa màn hình bằng mẫu hình (**Pattern Lock 3×3** tương tự trên điện thoại thông minh) chạy trên kit **STM32F429I-DISC1** sử dụng **TouchGFX**, đáp ứng 3 chức năng cốt lõi:
- **Đăng ký (Register & Confirm)**: Nhấn giữ nút nhấn có sẵn trên kit (**USER B1 - `PA0`**) liên tục trong **3 giây** để chuyển sang chế độ đăng ký pattern mới, vẽ xác nhận 2 lần và lưu trữ vĩnh viễn vào bộ nhớ Flash nội để đọc lại khi khởi động lại thiết bị.
- **Kiểm tra (Verify & Lockout)**: Ở trạng thái bình thường, thiết bị ở trạng thái khóa và hiển thị lưới 9 điểm cho phép người dùng vuốt nhập pattern. Nếu mở khóa thành công, màn hình hiển thị thông báo và tự động quay về trạng thái khóa sau vài giây.
- **Lưu trữ vĩnh viễn (Persistent Flash Storage)**: Dữ liệu pattern không bị mất khi nhấn Reset hoặc ngắt nguồn thiết bị.

### Sản phẩm
Hệ thống hoàn thiện chạy ổn định trên kit **STM32F429I-DISC1** với giao diện Dark Mode (240×320 RGB565), bổ sung các cơ chế tối ưu thực tế:
- Lưới 9 điểm chuẩn Android: yêu cầu 4–9 điểm, không trùng lặp, tự động nối điểm trung gian (8 cặp 2 chiều), tối ưu chống nhả tay thoáng qua (**70 ms** micro-drop debounce) và phân tách bán kính bắt điểm (`R_hit_press = 24 px`, `R_hit_drag = 18 px`) cho cảm ứng điện trở STMPE811.
- Khởi động lần đầu (Flash trống) tự động vào chế độ đăng ký; các lần đổi pattern sau (giữ `PA0` 3 giây) có thanh tiến trình và nút `CANCEL` để hủy.
- Mở khóa đúng hiển thị `UNLOCKED!` + bật LED xanh `LD3`, tự động khóa lại sau **5 giây**.
- Nhập sai 5 lần liên tiếp tạm khóa đếm ngược **15 giây** (`LOCKED OUT`) + nhấp nháy LED đỏ `LD4` (giữ `PA0` 3 giây vẫn có thể ghi đè để đăng ký lại).
- Lưu trữ trên **Flash Sector 23** (`0x081E0000`, 128 KB) dạng **append-only 32-byte slot** (< 1 ms, không gây đơ màn hình), kèm **Software CRC32**, **atomic commit** và chống **torn-write**.

### Ảnh minh họa
<p align="center">
  <!-- Thay đường dẫn bằng ảnh chụp thực tế của kit -->
  <i>(Chèn ảnh tổng quan kit STM32F429I-DISC1 chạy ứng dụng tại <code>docs/images/overview.jpg</code>)</i><br>
  <b>Hình 1.</b> Tổng quan hệ thống Security Pattern trên kit STM32F429I-DISC1.
</p>

---

## 2. TÁC GIẢ

| STT | Họ và tên | Mã số sinh viên |
| :-: | :--- | :-: |
| 1 | *Lương Đức Mạnh* | *20235152* |

---

## 3. MÔI TRƯỜNG HOẠT ĐỘNG

- **Phần cứng**:
  - Kit phát triển **STM32F429I-DISC1** (MCU STM32F429ZIT6, Cortex-M4F 180 MHz, 2 MB Flash Dual-Bank, 256 KB RAM, thạch anh ngoài HSE 8 MHz).
  - Màn hình LCD TFT 2.4" 240×320 RGB565 (driver ILI9341 qua `SPI5` + `LTDC`, framebuffer 8 MB trên `FMC SDRAM` tại `0xD0000000`, tăng tốc đồ họa `DMA2D`).
  - Cảm ứng điện trở **STMPE811** qua `I2C3`.
  - Nút nhấn **USER B1 (`PA0`)** mức tích cực cao (Active HIGH, giữ 3 giây để đăng ký).
  - LED trạng thái: **`LD3` (`PG13` - Xanh lá)** và **`LD4` (`PG14` - Đỏ)**.
- **Phần mềm & Công cụ**:
  - **TouchGFX Designer 4.27.0** (kiến trúc MVP với **2 Custom Container** + **6 Screen** khớp 1-1 với máy trạng thái, dùng `SlideTransition` / `FadeAnimator` / `MoveAnimator`, `CanvasBufferSize = 12288` do Designer quản lý trong `ViewBase`).
  - **STM32CubeIDE** (ARM GCC Toolchain, ST-LINK GDB Server).
  - **FreeRTOS (CMSIS-RTOS v2)** chạy mô hình **1 luồng chính duy nhất (`GUI_Task`**, stack 32 KB) và HAL Timebase Timer (`stm32f4xx_hal_timebase_tim.c`).
  - Bộ nhớ Flash nội: **Sector 23** (`0x081E0000` – `0x081FFFFF`, 128 KB, tách riêng trong `STM32F429XX_FLASH.ld`).

---

## 4. THIẾT KẾ HỆ THỐNG

### 4.1. Kiến trúc phần mềm

```text
+------------------------------------------------------------------------+
|            TouchGFX Layer (C++ / MVP - 240x320 - 1 GUI_Task)           |
|  +---------------------------+      +-------------------------------+  |
|  |   2 Custom Containers     |      |   6 Screens (1-1 với FSM)     |  |
|  |  - HoldBar (BoxProgress PA0) |      |  - ScreenLock (Startup)       |  |
|  |  - PatternGrid +            |      |  - ScreenUnlocked (OK, 5s)    |  |
|  |    PatternLockWidget        |      |  - ScreenLockout (!, 15s)     |  |
|  +---------------------------+      |  - ScreenRegisterDraw + Cancel|  |
|                                     |  - ScreenRegisterConfirm      |  |
|                                     |  - ScreenRegisterSaved (SAVED)|  |
|                                     +---------------+---------------+  |
|                                                     |                  |
|                                     +---------------v---------------+  |
|                                     |  Designer CustomActions +     |  |
|                                     |  6 Presenters                 |  |
|                                     +---------------+---------------+  |
|                                                     |                  |
|                                     +---------------v---------------+  |
|                                     |   Model::tick() (HAL_GetTick) |  |
|                                     +-------+---------------+-------+  |
+---------------------------------------------|---------------|----------+
                                              |               |
+---------------------------------------------v---------------v----------+
|          Application Logic Layer (Pure C - Unit Testable)              |
|  +---------------------------+      +-------------------------------+  |
|  |     pattern_logic.c       |<-----|         pattern_fsm.c         |  |
|  | (3x3 rules, midpoint)     |      | (Unlock 5s, Lockout 15s, Reg) |  |
|  +---------------------------+      +-------+---------------+-------+  |
+---------------------------------------------|---------------|----------+
                                              |               |
+---------------------------------------------v---------------v----------+
|             Hardware Service Layer (STM32F429 HAL)                     |
|  +--------------------+  +--------------------+  +------------------+  |
|  | pattern_storage.c  |  |  button_handler.c  |  |   led_status.c   |  |
|  | (Flash Sector 23,  |  | (PA0 30ms debounce |  | (LD3 PG13,       |  |
|  |  Append + SW CRC32)|  |  + 3000ms hold)    |  |  LD4 PG14)       |  |
|  +--------------------+  +--------------------+  +------------------+  |
+------------------------------------------------------------------------+
```

### 4.2. Đánh số 9 điểm (lưới 3x3)

Vùng lưới `PatternGrid` / `PatternLockWidget` đặt tại `(x = 0, y = 84)` kích thước `240 × 190 px`, bước lưới `65 px`:

```text
    Cột 0 (x=55)      Cột 1 (x=120)     Cột 2 (x=185)
         |                 |                 |
         v                 v                 v
       ( 0 ) ------------ ( 1 ) ------------ ( 2 )   <- Hàng 0 (y_screen = 114, y_local = 30)
         |                 |                 |
       ( 3 ) ------------ ( 4 ) ------------ ( 5 )   <- Hàng 1 (y_screen = 179, y_local = 95)
         |                 |                 |
       ( 6 ) ------------ ( 7 ) ------------ ( 8 )   <- Hàng 2 (y_screen = 244, y_local = 160)
```

- **Bán kính bắt điểm**: `R_hit_press = 24 px` khi mới chạm, thu nhỏ còn `R_hit_drag = 18 px` khi đang kéo (khoảng cách từ tâm điểm giữa tới đường chéo chữ L là ~29.1 px > 18 px nên không bị dính nhầm).
- **Quy tắc tự động chèn điểm trung gian**: Nếu `(r1 + r2)` chẵn và `(c1 + c2)` chẵn (vd `0→2` chèn `1`, `0→8` chèn `4`, `2→6` chèn `4`...) mà điểm giữa chưa có trong pattern thì tự động thêm vào trước điểm đích.

### 4.3. Máy trạng thái

```text
                          [Power On / Reset]
                                  |
                  +---------------+---------------+
                  | (Flash trống / lỗi CRC)       | (Đọc được pattern hợp lệ)
                  v                               v
         +-----------------+             +-----------------+
         |  REGISTER_DRAW  |<-- PA0 3s --|     LOCKED      |<---------+
         | (Vẽ mẫu mới)    |--- CANCEL ->| (Chờ nhập mẫu)  |          |
         +--------+--------+ (nếu có cũ) +---+----+--------+          |
                  |                          |    |                   |
     (>= 4 điểm)  |           (Đúng mẫu)     |    | (Sai lần thứ 5)   |
                  v                          |    v                   |
         +-----------------+                 |  +-------------+       |
         |REGISTER_CONFIRM |                 |  |   LOCKOUT   |       |
         | (Vẽ xác nhận)   |--(Lệch/PA0 3s)->|  | (Chờ 15s)   |--15s--+
         +--------+--------+   về DRAW       |  +------+------+       |
                  |                          |         | (PA0 3s      |
       (Khớp lần 1 -> Ghi Flash)             |         |  override)   |
                  v                          v         +-> DRAW       |
         +-----------------+          +-------------+                 |
         | REGISTER_SAVED  |-- 2s --->|  UNLOCKED   |                 |
         | (Lưu thành công)|          | (Mở khóa 5s)|------ 5s -------+
         +-----------------+          +------+------+
                                             | (PA0 3s)
                                             +-> REGISTER_DRAW
```

### 4.4. Lưu trữ vĩnh viễn trên Flash (Sector 23)

Trong `STM32F429XX_FLASH.ld`, 128 KB cuối của Flash nội được tách khỏi vùng code/assets:

```text
0x08000000  [ FLASH         : 1920 KB (Sectors 0..22) - Code & TouchGFX Assets ]
0x081E0000  [ FLASH_STORAGE :  128 KB (Sector 23)     - 4.096 slots x 32 bytes ]
0x08200000
```

- **Bản ghi 32 byte (`PatternFlashRecord_t`)**: `magic` (`0x50415454` = `"PATT"`), `version` (`1`), `length` (`4..9`), `dots[9]`, `sequence` (tăng dần), `crc32` (Software CRC32 IEEE 802.3 của 28 byte đầu).
- **Cơ chế an toàn**:
  - Quét ngược tìm slot trống tiếp theo bằng kiểm tra toàn bộ 8 word `== 0xFFFFFFFF` (tránh ghi đè lên slot bị ghi dở khi mất điện đột ngột).
  - Ghi theo thứ tự **atomic commit**: ghi `words[1..7]` trước, ghi `words[0]` (`magic`) sau cùng.
  - Chỉ xóa `FLASH_SECTOR_23` khi đầy cả 4.096 slot; sau khi ghi xong tiến hành reset ART Flash Data Cache để đọc lại chính xác ngay lập tức.

### 4.5. Bảng thành phần

| Thành phần | Vai trò |
| :--- | :--- |
| `STM32F429XX_FLASH.ld` | Tách vùng `FLASH_STORAGE` (128 KB, `0x081E0000`) và giữ nguyên `SDRAM` |
| `Core/Inc/main.h`, `Core/Src/main.c` | Khởi tạo ngoại vi STM32F429 + GPIO cho nút `PA0` và LED `PG13`/`PG14` |
| `Core/Src/pattern_logic.c/.h` | Quy tắc lưới 3×3 Android, kiểm tra hợp lệ, tự động nối điểm trung gian, so sánh |
| `Core/Src/pattern_fsm.c/.h` | Máy trạng thái ứng dụng thống nhất theo mốc `now_ms`, quản lý 5s unlock & 15s lockout |
| `Core/Src/pattern_storage.c/.h` | Đọc/ghi append-only trên Flash Sector 23, Software CRC32, chống torn-write |
| `Core/Src/button_handler.c/.h` | Chống dội phím 30 ms, đếm giữ liên tục 3000 ms (one-shot) và tính tiến độ `0..100%` |
| `Core/Src/led_status.c/.h` | Điều khiển LED `LD3` (Green) và `LD4` (Red) theo trạng thái hệ thống |
| `TouchGFX/assets/texts/texts.xml` | Khai báo các Typography (`Title`, `Subtitle`, `Button`, `Large`...) và Text IDs cho 6 màn hình |
| `TouchGFX/SecurityPattern.touchgfx` | Định nghĩa 2 Custom Container (`HoldBar`, `PatternGrid`), 6 Screen có chữ/màu riêng, `CustomActions` & mũi tên chuyển Screen |
| `TouchGFX/gui/.../HoldBar.cpp/.hpp` | Custom Container quản lý `holdProgress` giữ `PA0` 3s và helper UI dùng chung (`PatternUi`) |
| `TouchGFX/gui/.../PatternGrid.cpp/.hpp` | Custom Container chứa 18 hình `Circle` và gắn `PatternLockWidget` bên dưới |
| `TouchGFX/gui/.../PatternLockWidget.cpp/.hpp` | Widget lưới 9 điểm dùng `Circle` + `Line`, tối ưu chạm/kéo cho cảm ứng điện trở |
| `TouchGFX/gui/.../Model.cpp/.hpp` | Đọc `HAL_GetTick()` và `PA0` trong `Model::tick()`, cập nhật FSM & LED (hỗ trợ `#ifndef SIMULATOR`) |
| `TouchGFX/gui/src/screen*_screen/` | 6 cặp `View` / `Presenter`: `ScreenLock`, `ScreenUnlocked`, `ScreenLockout`, `ScreenRegisterDraw`, `ScreenRegisterConfirm`, `ScreenRegisterSaved` |
| `Tests/test_pattern.c` | Bộ kiểm thử tự động (Host Unit Tests) chạy bằng `gcc` trên PC |

### 4.6. Đặc tả hàm chính

#### `Core/Inc/pattern_logic.h`
```c
void   Pattern_Reset(Pattern_t *p);                        // Xóa pattern về trạng thái rỗng
int8_t Pattern_GetMidpoint(uint8_t from, uint8_t to);      // Tìm điểm trung gian giữa 2 điểm (-1 nếu không có)
bool   Pattern_AddDot(Pattern_t *p, uint8_t dot);          // Thêm điểm (tự chèn trung gian nếu chưa chọn)
bool   Pattern_IsValid(const Pattern_t *p);                // Kiểm tra độ dài 4..9 và không trùng điểm
bool   Pattern_Equals(const Pattern_t *a, const Pattern_t *b); // So sánh 2 pattern
```

#### `Core/Inc/pattern_fsm.h`
```c
void     PatternFSM_Init(PatternFSM_t *fsm, PatternLoadFn_t load_fn, PatternSaveFn_t save_fn, uint32_t now_ms);
void     PatternFSM_Tick(PatternFSM_t *fsm, uint32_t now_ms);                       // Cập nhật timeout 5s / 15s / 2s
void     PatternFSM_OnPatternSubmitted(PatternFSM_t *fsm, const Pattern_t *in, uint32_t now_ms); // Xử lý pattern vừa vẽ
void     PatternFSM_OnLongPress3s(PatternFSM_t *fsm, uint32_t now_ms);              // Chuyển sang chế độ đăng ký
void     PatternFSM_OnCancel(PatternFSM_t *fsm, uint32_t now_ms);                   // Hủy đăng ký về LOCKED
uint32_t PatternFSM_GetRemainingMs(const PatternFSM_t *fsm, uint32_t now_ms);       // Thời gian đếm ngược còn lại
```

#### `Core/Inc/pattern_storage.h` & `Core/Inc/button_handler.h`
```c
bool     PatternStorage_Load(Pattern_t *out);              // Đọc bản ghi hợp lệ mới nhất từ Flash Sector 23
bool     PatternStorage_Save(const Pattern_t *in);         // Ghi append-only 32B (atomic commit + SW CRC32)
bool     ButtonHandler_Update(ButtonHandler_t *btn, bool is_pressed, uint32_t now_ms); // Trả true 1 lần khi giữ >= 3s
uint8_t  ButtonHandler_GetProgressPct(const ButtonHandler_t *btn); // Tiến độ giữ nút 0..100%
```

#### `TouchGFX/gui/` (`Model`, `HoldBar`, `PatternGrid`, 6 Screens)
```cpp
void Model::tick();                                        // Polling PA0, cập nhật FSM/LED, đẩy trạng thái lên Presenter
void HoldBar::updateProgress(bool isHoldingBtn, uint8_t holdPct); // Cập nhật BoxProgress giữ PA0 3s
void PatternLockWidget::handleClickEvent(const ClickEvent& evt); // Bắt điểm đầu (R=24px) & bắt đầu đếm 70ms khi nhả tay
void PatternLockWidget::handleDragEvent(const DragEvent& evt);   // Bắt điểm khi kéo (R=18px) & vẽ đoạn rubber-band
void PatternLockWidget::tick(uint32_t nowMs);              // Chốt pattern sau 70ms nhả tay liên tục
void Screen*View::routeToState(PatternState_t next, ...);  // Gọi Custom Action do Designer sinh để chuyển Screen
```

---

## 5. HƯỚNG DẪN SỬ DỤNG

1. **Khởi động lần đầu (Flash trống)**: Thiết bị tự động vào màn hình `REGISTER NEW`.
   - Vuốt nối từ **4 đến 9 điểm** để tạo pattern (nếu dưới 4 điểm hệ thống báo `At least 4 dots required`).
   - Vẽ lại đúng mẫu đó ở bước `CONFIRM PATTERN`. Nếu khớp, màn hình báo `PATTERN SAVED!` (xanh lá), lưu xuống Flash Sector 23 và tự chuyển sang `DRAW PATTERN` sau 2 giây.
2. **Mở khóa ở trạng thái bình thường**:
   - Vuốt đúng mẫu đã đăng ký → màn hình hiện `UNLOCKED!`, LED `LD3` sáng, đếm ngược và tự động khóa lại sau **5 giây**.
   - Vuốt sai mẫu → màn hình báo `WRONG PATTERN` kèm số lần sai (`x/5`), LED `LD4` sáng. Sai **5 lần liên tiếp** → thiết bị vào `LOCKED OUT` đếm ngược **15 giây**.
3. **Đổi pattern mới bất kỳ lúc nào**:
   - Nhấn và giữ nút xanh **USER (`PA0`)** liên tục **3 giây** (thanh tiến trình màu cam chạy đầy và LED `LD3` nhấp nháy).
   - Thiết bị chuyển sang `REGISTER NEW` để tạo & xác nhận mẫu mới (có thể bấm nút `CANCEL` ở dưới màn hình để quay lại mẫu cũ).
4. **Kiểm tra lưu trữ vĩnh viễn**:
   - Nhấn nút đen **RESET (B2)** hoặc rút nguồn cấp lại → mẫu vừa lưu vẫn hoạt động bình thường.

---

## 6. BUILD & NẠP

### Build và nạp trên STM32CubeIDE
1. Mở **STM32CubeIDE** → chọn **File → Import... → General → Existing Projects into Workspace**.
2. Trỏ tới đúng thư mục con **`STM32CubeIDE`** trong repo (không tích *Copy projects into workspace*) → bấm **Finish**.
3. Bấm **Project → Build Project (`Ctrl+B`)**.
4. Kết nối kit **STM32F429I-DISC1** qua cổng USB ST-LINK → bấm **Run** hoặc **Debug** để nạp firmware lên board.

### Chạy Host Unit Tests trên PC (tùy chọn)
```bash
gcc -Wall -Wextra -Werror -std=c11 -DHOST_TEST -I Core/Inc \
    Core/Src/pattern_logic.c \
    Core/Src/pattern_fsm.c \
    Core/Src/button_handler.c \
    Core/Src/pattern_storage.c \
    Tests/test_pattern.c \
    -o Tests/test_pattern
./Tests/test_pattern
```

---

## 7. KẾT QUẢ

### Video sản phẩm
<!-- Kéo thả file demo.mp4 vào GitHub để nhúng trình phát video trực tiếp, hoặc dán link video -->
- *(Chèn video demo thực tế trên kit STM32F429I-DISC1 tại đây)*

### Ảnh chụp sản phẩm

<p align="center">
  <!-- <img src="docs/images/first_boot.jpg" width="320"><br> -->
  <b>Hình 2.</b> Màn hình đăng ký pattern lần đầu khi Flash trống (<code>REGISTER NEW</code>).
</p>

<p align="center">
  <!-- <img src="docs/images/locked.jpg" width="320"><br> -->
  <b>Hình 3.</b> Màn hình khóa hiển thị lưới 9 điểm (<code>DRAW PATTERN</code>).
</p>

<p align="center">
  <!-- <img src="docs/images/unlocked.jpg" width="320"><br> -->
  <b>Hình 4.</b> Mở khóa thành công (<code>UNLOCKED!</code>), LED LD3 sáng và đếm ngược tự khóa 5 giây.
</p>

<p align="center">
  <!-- <img src="docs/images/lockout.jpg" width="320"><br> -->
  <b>Hình 5.</b> Tạm khóa đếm ngược 15 giây sau 5 lần nhập sai liên tiếp (<code>LOCKED OUT</code>).
</p>

<p align="center">
  <!-- <img src="docs/images/register_confirm.jpg" width="320"><br> -->
  <b>Hình 6.</b> Giữ nút USER (PA0) 3 giây để đăng ký & xác nhận pattern mới (<code>CONFIRM PATTERN</code>).
</p>
