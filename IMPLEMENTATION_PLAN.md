# Kế hoạch triển khai: Hệ thống khóa màn hình Pattern Lock trên STM32F429I-DISC1 & TouchGFX

## Mục tiêu dự án
Xây dựng ứng dụng mở khóa bằng mẫu hình (**Pattern Lock 3×3** giống điện thoại) chạy trên kit **STM32F429I-DISC1** sử dụng **TouchGFX 4.27.0** và **STM32CubeIDE**, với 3 chức năng cốt lõi:
1. **Đăng ký (Register & Confirm)**: Nhấn giữ nút **USER màu xanh dương (B1 - `PA0`)** trên kit đủ **3 giây** để vào chế độ tạo pattern mới, vẽ 2 lần để xác nhận, và lưu vĩnh viễn xuống Flash nội. Lần khởi động đầu tiên (Flash trống/chưa có pattern) tự động vào thẳng chế độ đăng ký (ẩn nút `CANCEL` cho đến khi lưu xong pattern đầu tiên); các lần đăng ký lại sau có nút `CANCEL`.
2. **Kiểm tra (Verify & Lockout)**: Ở trạng thái khóa, hiển thị lưới 9 điểm cho phép người dùng vuốt nhập pattern theo chuẩn Android (tối thiểu 4 điểm, tối đa 9 điểm, tự động nối điểm trung gian).
   - Nhập đúng: hiển thị thông báo `UNLOCKED!` (xanh lá + LED `LD3`), tự động khóa lại sau **5 giây**.
   - Nhập sai: báo lỗi đỏ + LED `LD4` + còi bíp ngắn (`PG2`, 200 ms); nhập sai **5 lần liên tiếp** sẽ tạm khóa đếm ngược **15 giây** + còi bíp dài **1000 ms** (giữ `PA0` 3s vẫn có thể ghi đè để đăng ký lại).
3. **Lưu trữ vĩnh viễn (Persistent Flash Storage)**: Lưu pattern vào **Flash Sector 23** (`0x081E0000`, Bank 2, 128 KB) kèm Magic + Software CRC32 và cơ chế ghi nối tiếp (append-only 32-byte slot) để ghi tức thời (< 1 ms, không đơ màn hình) và đọc lại sau khi reset/mất nguồn.

---

## Hiện trạng repo `SecurityPattern` & Các quyết định thiết kế đã chốt

### 1. Hiện trạng phần cứng & TouchGFX trong repo
- **Nền TouchGFX đã sẵn sàng**: Project được tạo từ TouchGFX Designer **4.27.0** cho **STM32F429I-DISC1** — đã cấu hình đầy đủ `LTDC` (240×320 RGB565), `SPI5` (ILI9341), `FMC` (8 MB SDRAM tại `0xD0000000`), `DMA2D`, `I2C3` (STMPE811 touch controller), `CRC`, `FreeRTOS` (`GUI_Task` 32 KB) và `HSE_VALUE = 8000000U`.
- **Linker Script đang dùng**: Cả `STM32CubeIDE/.project` và `gcc/Makefile` đều dùng `STM32F429XX_FLASH.ld` ở thư mục gốc (có vùng `SDRAM` và section `TouchGFX_Framebuffer` cần giữ nguyên).
- **Cấu trúc UI TouchGFX đã triển khai**: `TouchGFX/SecurityPattern.touchgfx` thiết kế theo kiến trúc **2 Custom Container (`HoldBar`, `PatternGrid`) + 6 Screen khớp 1-1 với máy trạng thái** (`ScreenLock`, `ScreenUnlocked`, `ScreenLockout`, `ScreenRegisterDraw`, `ScreenRegisterConfirm`, `ScreenRegisterSaved`). Mỗi Screen tự sở hữu chữ/màu mặc định, nút bấm, và các Interaction `CustomActions` (`TriggerWhen` → `ActionGotoScreen`) do TouchGFX Designer sinh sẵn; code được sinh bằng TouchGFX Designer 4.27.0 (`tgfx generate` / `F4`).
- **Luồng thực thi FreeRTOS**: Trong `Core/Src/main.c`, `defaultTask` được comment bỏ để hệ thống chỉ chạy **1 luồng thực thi duy nhất (`GUI_Task`, stack 32 KB)** cho cả TouchGFX lẫn `Model::tick()`.
- **GPIO đã khởi tạo**: `Core/Src/main.c` và `Core/Inc/main.h` cấu hình chân `PA0` (`USER_BTN_Pin`, Input NoPull), `PG13`/`PG14` (`LD3_GREEN_Pin`/`LD4_RED_Pin`, Output Push-Pull) và `PG2` (`BUZZER_Pin`, Output Push-Pull).
- **STM32CubeIDE project links**: `STM32CubeIDE/.project` dùng `<linkedResources>` tường minh; `touchgfx update_project` tự động đồng bộ các file TouchGFX mới và đã khai báo link cho 5 file C trong `Core/Src/`.

### 2. Quyết định thiết kế đã thống nhất
- **Nút đăng ký (giữ 3s)**: Nút **USER màu xanh dương (B1 - `PA0`)** (Active HIGH).
- **Toolchain chính**: **TouchGFX Designer (Generate Code) + STM32CubeIDE** (đồng thời tương thích `gcc/Makefile`).
- **First boot (Flash trống)**: Tự động vào `REGISTER_DRAW` (không cho `CANCEL` cho đến khi lưu pattern đầu tiên); các lần đăng ký lại sau có nút `CANCEL`.
- **Mở khóa & chống thử sai**: Tự khóa lại sau **5 giây** khi unlock thành công; tạm khóa đếm ngược **15 giây** sau **5 lần nhập sai liên tiếp** (giữ `PA0` 3s vẫn ghi đè được).
- **Ngôn ngữ & phản hồi phần cứng**: Giao diện **tiếng Anh** (Dark Mode 240×320, font `verdana.ttf` với wildcard ASCII `0x20-0x7E`) + thanh progress mảnh khi giữ `PA0` + LED **`LD3` (`PG13` Green)**, **`LD4` (`PG14` Red)** và còi chủ động **`BUZZER` (`PG2`, Active HIGH)**.

---

## Kiến trúc hệ thống & Sơ đồ trạng thái

### 1. Kiến trúc phân lớp (Decoupled Architecture)

```mermaid
flowchart TD
    subgraph UI["TouchGFX Layer (C++ / MVP - 240x320 Dark Mode - 1 GUI_Task)"]
        HB["HoldBar Container\n(BoxProgress giữ PA0 3s)"]
        PG["PatternGrid Container\n(18 Circles + PatternLockWidget)"]
        SC["6 Screens khớp 1-1 FSM\n(Title/Sub/Colors/Cancel + Designer Change Screen Interactions)"]
        PR["6 Presenters\n(routeToState qua Designer CustomActions)"]
        M["Model::tick() (~60Hz, HAL_GetTick)"]
        HB <--> SC
        PG <--> SC
        SC <--> PR <--> M
    end

    subgraph Core["Application Logic Layer (Pure C - Host Unit Testable)"]
        PL["pattern_logic.c/.h\n(Android 3x3 rules, midpoint, compare)"]
        SM["pattern_fsm.c/.h\n(FSM, 5s unlock, 15s lockout, callbacks)"]
    end

    subgraph HAL["Hardware Service Layer (STM32F429 HAL)"]
        FS["pattern_storage.c/.h\n(Flash Sector 23, Append-only 32B slots + SW CRC32)"]
        BTN["button_handler.c/.h\n(PA0 30ms debounce + 3000ms long-press)"]
        LED["led_status.c/.h\n(LD3 PG13, LD4 PG14, Buzzer PG2)"]
    end

    M --> SM
    M --> BTN
    M --> LED
    SM --> PL
    SM --> FS
```

### 2. Máy trạng thái (Finite State Machine)

```mermaid
stateDiagram-v2
    [*] --> Init: Power On / Reset
    Init --> REGISTER_DRAW: Flash trống / lỗi CRC
    Init --> LOCKED: Đọc được Pattern hợp lệ

    LOCKED --> UNLOCKED: Pattern đúng
    LOCKED --> LOCKED: Pattern sai (< 5 lần)\n[Báo đỏ 1s]
    LOCKED --> LOCKOUT: Pattern sai lần thứ 5

    UNLOCKED --> LOCKED: Sau 5 giây tự động khóa

    LOCKOUT --> LOCKED: Hết đếm ngược 15 giây

    LOCKED --> REGISTER_DRAW: Giữ PA0 >= 3s
    UNLOCKED --> REGISTER_DRAW: Giữ PA0 >= 3s
    LOCKOUT --> REGISTER_DRAW: Giữ PA0 >= 3s (Hardware override)

    REGISTER_DRAW --> REGISTER_CONFIRM: Vẽ hợp lệ (>= 4 điểm)
    REGISTER_DRAW --> LOCKED: Nhấn nút CANCEL\n(nếu đã có pattern cũ)

    REGISTER_CONFIRM --> REGISTER_SAVED: Khớp lần 1 -> Ghi Flash
    REGISTER_CONFIRM --> REGISTER_DRAW: Không khớp\n[Báo đỏ 1.5s, vẽ lại]
    REGISTER_CONFIRM --> REGISTER_DRAW: Giữ PA0 >= 3s (bắt đầu lại)
    REGISTER_CONFIRM --> LOCKED: Nhấn nút CANCEL\n(nếu đã có pattern cũ)

    REGISTER_SAVED --> LOCKED: Sau 2 giây
    REGISTER_SAVED --> REGISTER_DRAW: Giữ PA0 >= 3s
```

> **Lưu ý edge case nút `PA0` 3s**: Khi đang ở `REGISTER_DRAW`, sự kiện giữ `PA0` 3s được bỏ qua; khi ở `REGISTER_CONFIRM` hoặc `REGISTER_SAVED`, giữ `PA0` 3s sẽ quay về `REGISTER_DRAW` để bắt đầu vẽ mới.

---

## Chi tiết các thành phần triển khai

### Thành phần 1: Bản đồ bộ nhớ, GPIO & Cấu hình STM32CubeIDE

#### [MODIFY] `STM32F429XX_FLASH.ld`
Tách riêng **128 KB cuối cùng (Sector 23, `0x081E0000`)** ra khỏi vùng `FLASH` chứa code/assets, giữ nguyên toàn bộ `CCMRAM`, `RAM`, `SDRAM` và section `TouchGFX_Framebuffer`:
```ld
MEMORY
{
  CCMRAM        (xrw) : ORIGIN = 0x10000000, LENGTH = 64K
  RAM           (xrw) : ORIGIN = 0x20000000, LENGTH = 192K
  FLASH         (rx)  : ORIGIN = 0x08000000, LENGTH = 1920K
  FLASH_STORAGE (r)   : ORIGIN = 0x081E0000, LENGTH = 128K
  SDRAM         (xrw) : ORIGIN = 0xD0000000, LENGTH = 8M
}
```

#### [MODIFY] `Core/Inc/main.h` & `Core/Src/main.c`
Bổ sung định nghĩa chân trong khối `USER CODE BEGIN Private defines` của `main.h` và khởi tạo GPIO trong khối `USER CODE BEGIN MX_GPIO_Init_2` của `main.c` (an toàn khi regenerate bằng CubeMX):
- `USER_BTN_Pin` = `GPIO_PIN_0`, `USER_BTN_GPIO_Port` = `GPIOA` (`GPIO_MODE_INPUT`, `GPIO_NOPULL`, Active HIGH — kit đã có pull-down R16 ngoài).
- `LD3_GREEN_Pin` = `GPIO_PIN_13`, `LD4_RED_Pin` = `GPIO_PIN_14`, `BUZZER_Pin` = `GPIO_PIN_2`, Port `GPIOG` (`GPIO_MODE_OUTPUT_PP`, `GPIO_NOPULL`, mức ban đầu `GPIO_PIN_RESET`). *(Lưu ý: không dùng `PE8` vì `PE8` là chân `FMC_D5` nối cứng SDRAM).*

#### [MODIFY] `STM32CubeIDE/.project`
Thứ tự thực hiện: chạy **Generate Code (F4)** trong TouchGFX Designer trước (`PostGenerateTargetCommand` chạy `touchgfx update_project` để tự đăng ký các file trong `TouchGFX/gui/`), **sau đó** bổ sung `<link>` trong `<linkedResources>` của `STM32CubeIDE/.project` cho 5 file C mới trong `Core/Src/`:
- `Core/Src/pattern_logic.c`
- `Core/Src/pattern_fsm.c`
- `Core/Src/pattern_storage.c`
- `Core/Src/button_handler.c`
- `Core/Src/led_status.c`
*(Lưu ý: `gcc/Makefile` đã tự quét đệ quy `Core/Src` và `TouchGFX/gui/src` nên không cần sửa Makefile.)*

---

### Thành phần 2: Logic Pattern & Máy trạng thái (Pure C, độc lập phần cứng)

#### [NEW] `Core/Inc/pattern_logic.h` & `Core/Src/pattern_logic.c`
Đóng gói toàn bộ thuật toán lưới 3×3 chuẩn Android (9 điểm `0..8` theo hàng ngang):
```c
#define PATTERN_MIN_LEN 4U
#define PATTERN_MAX_LEN 9U

typedef struct {
    uint8_t dots[PATTERN_MAX_LEN];
    uint8_t length;
} Pattern_t;

void   Pattern_Reset(Pattern_t *p);
bool   Pattern_Contains(const Pattern_t *p, uint8_t dot);
int8_t Pattern_GetMidpoint(uint8_t from, uint8_t to);
bool   Pattern_AddDot(Pattern_t *p, uint8_t dot);
bool   Pattern_IsValid(const Pattern_t *p);
bool   Pattern_Equals(const Pattern_t *a, const Pattern_t *b);
```
- `Pattern_GetMidpoint(from, to)`: trả về chỉ số điểm trung gian nếu `(r1 + r2) % 2 == 0 && (c1 + c2) % 2 == 0` và `from != to`, ngược lại trả về `-1`.
- `Pattern_AddDot`: tự động thêm điểm trung gian nếu chưa được chọn, sau đó thêm `dot` nếu chưa có và `length < 9`.

#### [NEW] `Core/Inc/pattern_fsm.h` & `Core/Src/pattern_fsm.c`
Quản lý toàn bộ trạng thái, thời gian, đếm sai và sự kiện:
- Enum trạng thái: `PATTERN_STATE_LOCKED`, `PATTERN_STATE_UNLOCKED`, `PATTERN_STATE_LOCKOUT`, `PATTERN_STATE_REGISTER_DRAW`, `PATTERN_STATE_REGISTER_CONFIRM`, `PATTERN_STATE_REGISTER_SAVED`.
- Enum phản hồi trực quan (`PatternFeedback_t`): `FEEDBACK_NONE`, `FEEDBACK_SUCCESS`, `FEEDBACK_ERROR`, `FEEDBACK_TOO_SHORT`, `FEEDBACK_MISMATCH`, `FEEDBACK_SAVE_ERROR`.
- Hằng số thời gian:
  - `UNLOCK_AUTO_LOCK_MS = 5000U`
  - `LOCKOUT_DURATION_MS = 15000U`
  - `MAX_WRONG_ATTEMPTS = 5U`
  - `FEEDBACK_ERROR_MS = 1000U`
  - `FEEDBACK_MISMATCH_MS = 1500U`
  - `FEEDBACK_SAVED_MS = 2000U`
- **Thống nhất thời gian theo `now_ms`**: `PatternFSM_Tick(uint32_t now_ms)` dùng mốc thời gian đơn điệu theo mili-giây (`HAL_GetTick()` trên STM32, hoặc tick ms trên Simulator) thay vì đếm số frame ~60 Hz, đảm bảo chính xác tuyệt đối các mốc 1s/1.5s/2s/5s/15s ngay cả khi FPS thực tế của LTDC/ILI9341 thay đổi.
- Dependency injection cho storage (`load_fn`, `save_fn`) giúp chạy unit test 100% trên PC mà không cần phần cứng STM32.

---

### Thành phần 3: Lưu trữ vĩnh viễn trên Flash nội (Sector 23)

#### [NEW] `Core/Inc/pattern_storage.h` & `Core/Src/pattern_storage.c`
- **Vùng nhớ**: `FLASH_SECTOR_23` (`0x081E0000`, 128 KB = 4.096 slot × 32 byte).
- **Cấu trúc bản ghi (32 byte, aligned 4, kiểm tra bằng `_Static_assert`)**:
  ```c
  #define PATTERN_FLASH_BASE      0x081E0000UL
  #define PATTERN_FLASH_SECTOR    FLASH_SECTOR_23
  #define PATTERN_FLASH_SIZE      (128UL * 1024UL)
  #define PATTERN_MAGIC           0x50415454UL /* "PATT" */
  #define PATTERN_VERSION         1U

  typedef struct __attribute__((aligned(4))) {
      uint32_t magic;       /* 0x50415454 - ghi sau cùng (atomic commit) */
      uint16_t version;     /* 1 */
      uint8_t  length;      /* 4..9 */
      uint8_t  reserved;    /* 0xFF */
      uint8_t  dots[9];     /* 0..8 */
      uint8_t  pad[3];      /* 0xFF */
      uint32_t sequence;    /* tăng dần mỗi lần lưu */
      uint32_t reserved2;   /* 0xFFFFFFFF */
      uint32_t crc32;       /* Software CRC32 (IEEE 802.3) của 28 byte đầu */
  } PatternFlashRecord_t;   /* đúng 32 byte */
  ```
- **Software CRC32** tách thành hàm `PatternStorage_CalcCrc32()` (không đụng ngoại vi Hardware CRC đang được TouchGFX sử dụng độc quyền).
- **An toàn ghi Flash trên STM32F429 Dual-Bank + FreeRTOS**:
  - **All-erased check chống torn-write**: Khi quét ngược từ cuối sector về đầu để tìm `last_used`, phải kiểm tra **toàn bộ 8 word (32 byte) của slot đều bằng `0xFFFFFFFF`** (không chỉ kiểm tra `magic == 0xFFFFFFFF`). Nhờ đó nếu mất điện giữa chừng khi mới ghi dở `words[1..7]` (slot hỏng nhưng `magic` vẫn là `0xFFFFFFFF`), lần ghi sau sẽ bỏ qua slot hỏng này và ghi vào `next_slot = last_used + 1`, tránh lỗi `PGAERR`/`PGPERR` hoặc hỏng dữ liệu.
  - Ghi vào `next_slot < 4096` tốn < 1 ms (không cần xóa sector); chỉ xóa `FLASH_SECTOR_23` (`FLASH_VOLTAGE_RANGE_3`) khi đầy 4.096 slot.
  - Xóa sạch cờ lỗi Flash ngay sau `HAL_FLASH_Unlock()`.
  - Atomic commit: ghi `words[1..7]` trước, ghi `words[0]` (`magic`) sau cùng.
  - Reset ART Flash Data Cache ngay sau `HAL_FLASH_Lock()` để CPU đọc được dữ liệu mới nhất.
  - Chỉ gọi từ ngữ cảnh `TouchGFX_Task`; **không** gọi `__disable_irq()` vì HAL dùng timer timebase (`stm32f4xx_hal_timebase_tim.c`) và LTDC cần ngắt VSYNC.

---

### Thành phần 4: Nút nhấn `PA0` (giữ 3s), LED & Còi phản hồi

#### [NEW] `Core/Inc/button_handler.h` & `Core/Src/button_handler.c`
- Chống dội phím 30 ms bằng polling theo `HAL_GetTick()` trong `Model::tick()` (~60 Hz).
- Trả về tiến độ `0..100%` trong lúc đang giữ nút (để vẽ thanh progress bar 3s trên màn hình).
- Kích hoạt cờ `one-shot` đúng 1 lần khi giữ liên tục đủ `3000 ms`, chỉ reset cờ sau khi người dùng thả nút.

#### [NEW] `Core/Inc/led_status.h` & `Core/Src/led_status.c`
- `LD3` (`PG13` Green): Sáng khi `UNLOCKED` hoặc `REGISTER_SAVED`; nhấp nháy nhanh (~150 ms) khi đang giữ nút `PA0` hướng tới 3s.
- `LD4` (`PG14` Red): Sáng/nhấp nháy khi nhập sai pattern hoặc đang trong trạng thái `LOCKOUT` 15 giây.
- `BUZZER` (`PG2` Active HIGH): Kêu **200 ms** (`BUZZER_ERROR_BEEP_MS`) mỗi lần nhập sai / quá ngắn / không khớp, và kêu **1000 ms** (`BUZZER_LOCKOUT_BEEP_MS`) khi vừa chuyển vào `LOCKOUT` (tắt ngay nếu nhấn giữ `PA0` 3s thoát `LOCKOUT`).

---

### Thành phần 5: Giao diện TouchGFX (240×320 Dark Mode, 6 Screen + 2 Custom Container)

#### Bố cục các màn hình (240 × 320 px)
1. **Custom Container `HoldBar` (`200 × 5` tại `x = 20, y = 70`)**: dùng chung trên cả 6 Screen, chứa thanh `BoxProgress holdProgress` (chỉ hiện khi giữ nút `PA0` 3s).
2. **Custom Container `PatternGrid` (`240 × 190` tại `y = 84`)**: dùng chung cho `ScreenLock`, `ScreenRegisterDraw`, `ScreenRegisterConfirm`, chứa `ring0..8` + `dot0..8` và gắn `PatternLockWidget` bên dưới (bước lưới 65 px tại `x = 55, 120, 185`, `y_local = 30, 95, 160`).
3. **6 Screen khớp 1-1 với `PatternState_t`** (`OverrideDefaultBufferSize = true`, `CanvasBufferSize = 12288` trong `FrontendHeap::views` `Partition`; mỗi Screen hiển thị trực tiếp `titleText`, `subtitleText`, màu sắc và nhãn trạng thái ngay trên Designer):
   - `ScreenLock` (Startup): `"DRAW PATTERN"` (trắng) + `PatternGrid`.
   - `ScreenUnlocked`: `"UNLOCKED!"` (xanh lá) + vòng tròn xanh lá `"OK"` + đếm ngược tự khóa 5s.
   - `ScreenLockout`: `"LOCKED OUT"` (đỏ) + vòng tròn đỏ `"!"` + rung cảnh báo + đếm ngược 15s.
   - `ScreenRegisterDraw` & `ScreenRegisterConfirm`: `"REGISTER NEW"` / `"CONFIRM PATTERN"` (vàng) + `PatternGrid` + `FlexButton cancelBtn` (`60, 282, 120, 30`, màu `#1E293B` và Interaction `OnCancel` cấu hình trực tiếp trên Designer).
   - `ScreenRegisterSaved`: `"PATTERN SAVED!"` (xanh lá) + vòng xanh lá `"SAVED"` + khóa lại sau 2s.
4. **Interactions chuyển màn hình trên Designer**: Dùng `CustomActions` + `TriggerWhen` (`"Call <ScreenName> <Action>"`) → `ActionGotoScreen` (`SlideTransition East/West` hoặc `NoTransition`) ngay trên từng Screen trong TouchGFX Designer, để Designer tự sinh `FrontendApplicationBase` và `FrontendHeapBase` chuẩn gốc.

```text
+----------------------------------+  y = 0
|  [Title / Sub riêng từng Screen] |  y = 12..66
|  [===== HoldBar PA0 3s ========] |  y = 70..75
+----------------------------------+
|  [PatternGrid (Lock/Reg)]        |  y = 84..274
|   HOẶC                           |
|  [Status Ring: OK / ! / SAVED]   |  y = 118..218 (Unlocked/Lockout/Saved)
+----------------------------------+
|  [ CANCEL ] (FlexButton Reg)     |  y = 282..312
+----------------------------------+  y = 320
```

#### Bảng màu (Dark Mode - RGB565)
| Thành phần | Màu Hex | Ý nghĩa |
|---|---|---|
| Nền màn hình | `#0F172A` | Dark Slate |
| Điểm chưa chọn (vòng ngoài / tâm) | `#334155` / `#64748B` | Idle |
| Điểm & đường đang vẽ | `#38BDF8` | Active Cyan-Blue |
| Mở khóa / Lưu thành công | `#22C55E` | Success Green |
| Sai mật khẩu / Tạm khóa | `#EF4444` | Error Red |
| Chế độ Đăng ký | `#F59E0B` | Amber Accent |

#### [MODIFY] `TouchGFX/assets/texts/texts.xml` & `TouchGFX/SecurityPattern.touchgfx`
- Cấu hình các Typography (`Title` 20px, `Subtitle` 14px, `Button` 16px, `Large` 40px dùng `verdana.ttf`, Bpp 4) với `WildcardCharacterRanges="0x20-0x7E"`.
- Định nghĩa `HoldBar`, `PatternGrid`, 6 Screen với chữ/màu mặc định riêng từng slide, `cancelBtn` màu `#1E293B`, `OnCancel` Interaction và các `CustomActions` chuyển Screen.

#### [NEW] `TouchGFX/gui/include/gui/common/PatternLockWidget.hpp` & `TouchGFX/gui/src/common/PatternLockWidget.cpp`
Custom Widget kế thừa `touchgfx::Container`:
- Dùng các Canvas Widget chuẩn của TouchGFX (`touchgfx::Line`, `touchgfx::PainterRGB565`) kết hợp 18 `touchgfx::Circle` do Designer sinh trong `PatternGridBase` và `canvasBuffer[12288]` do TouchGFX Designer cấp phát theo từng `ViewBase` trong `FrontendHeap::views` `Partition`.
- Tối ưu cho cảm ứng điện trở STMPE811:
  - Phân tách bán kính bắt điểm: `R_hit_press = 24 px` khi mới chạm (`PRESSED`), giảm xuống `R_hit_drag = 18 px` khi đang kéo (`DRAGGED`) để kéo đường chéo chữ L (`0 → 5`, khoảng cách tới tâm điểm `4` là ~29.1 px > 18 px) không bị dính nhầm điểm `4`.
  - Chống đứt nét thoáng qua (micro-drop debounce): nhận `uint32_t now_ms` trong `tick(now_ms)` và chờ đủ **70 ms** sau sự kiện `RELEASED` mới chốt pattern; nếu tay chạm lại trong 70 ms thì nối tiếp liền mạch.

#### [MODIFY] MVP Files (`TouchGFX/gui/...`)
- `Model.hpp` / `Model.cpp`:
  - Khởi tạo `PatternFSM_Init()` với `PatternStorage_Load`/`Save`; trong `Model::tick()` đọc `now_ms = HAL_GetTick()` và gọi thống nhất `ButtonHandler_Update(now_ms)`, `PatternFSM_Tick(now_ms)`, `LedStatus_Update(now_ms)` rồi đồng bộ trạng thái về `ModelListener`. Cung cấp `getLastNowMs()` để các màn đếm ngược hiển thị đúng ngay từ khung hình đầu.
  - **Tương thích TouchGFX Simulator (`#ifndef SIMULATOR`)**: bọc các lời gọi phụ thuộc `stm32f4xx_hal.h` (`pattern_storage`, `button_handler`, `led_status`, `HAL_GetTick`) bằng `#ifndef SIMULATOR` kèm stub nhẹ trên RAM cho nhánh `#else` để build chạy được trên cả Simulator lẫn kit STM32F429.
- `HoldBar.hpp/.cpp` & `PatternGrid.hpp/.cpp`:
  - `HoldBar` quản lý thanh `holdProgress` dùng chung cho 6 Screen và chứa namespace helper nhỏ `PatternUi` (`setHeaderText`, `triggerHeaderFade`, `triggerErrorShake`); `PatternGrid` gắn `PatternLockWidget` dưới 18 vòng tròn Designer.
- 6 cặp Presenter/View (`ScreenLock`, `ScreenUnlocked`, `ScreenLockout`, `ScreenRegisterDraw`, `ScreenRegisterConfirm`, `ScreenRegisterSaved`):
  - Mỗi Presenter phát hiện đổi trạng thái trong `onModelTick()` và gọi `view.routeToState(...)` để kích hoạt Custom Action do Designer sinh (`goUnlocked()`, `goLock()`, `goConfirm()`, `goSaved()`, ...); `ScreenUnlocked`/`ScreenLockout`/`ScreenRegisterSaved` giữ nguyên giao diện thiết kế từ Designer và chỉ cập nhật số giây đếm ngược qua wildcard khi cần.

---

## Kế hoạch kiểm thử (Verification Plan)

### 1. Kiểm thử tự động trên PC (Host Unit Tests)
Viết `Tests/test_pattern.c` và biên dịch chạy trực tiếp trên PC bằng `gcc` (không cần phần cứng):
```powershell
gcc -Wall -Wextra -Werror -std=c11 -DHOST_TEST -I Core/Inc Core/Src/pattern_logic.c Core/Src/pattern_fsm.c Core/Src/button_handler.c Core/Src/pattern_storage.c Core/Src/led_status.c Tests/test_pattern.c -o Tests/test_pattern.exe
.\Tests\test_pattern.exe
```
Các ca kiểm thử:
- **Pattern Logic**: từ chối `< 4` điểm, chấp nhận `4..9` điểm, không trùng điểm; kiểm tra đủ 8 cặp tự nối trung gian 2 chiều (`0↔2`, `3↔5`, `6↔8`, `0↔6`, `1↔7`, `2↔8`, `0↔8`, `2↔6`); xác nhận đường đi chữ L (`0→5`, `0→7`, `2→3`, ...) không chèn sai điểm giữa.
- **State Machine (`pattern_fsm`)**:
  - First boot (Flash trống) → `REGISTER_DRAW`, không cho Cancel.
  - Register + Confirm khớp → gọi mock save → `REGISTER_SAVED` → `LOCKED` sau 2000 ms.
  - Register + Confirm lệch → báo lỗi và quay lại `REGISTER_DRAW`.
  - Unlock đúng → `UNLOCKED` → tự khóa lại `LOCKED` sau 5000 ms.
  - Unlock sai 5 lần liên tiếp → `LOCKOUT` 15000 ms (bỏ qua pattern nhập trong lúc lockout) → quay về `LOCKED`.
  - Long-press 3000 ms → chuyển `REGISTER_DRAW` từ `LOCKED`/`UNLOCKED`/`LOCKOUT`/`REGISTER_CONFIRM`/`REGISTER_SAVED`, bỏ qua khi đang ở `REGISTER_DRAW`, và cho phép `CANCEL` quay về `LOCKED` khi đã có pattern cũ.
- **Button Handler & Flash Record Packing / Torn-Write / Software CRC32**: kiểm tra debounce 30 ms, one-shot 3000 ms, `sizeof(PatternFlashRecord_t) == 32`, phát hiện bit-flip bằng CRC32, và mô phỏng slot ghi dở (torn-write: dữ liệu khác `0xFF` nhưng `magic == 0xFFFFFFFF`) đảm bảo `Load` bỏ qua slot hỏng còn `Save` chọn `next_slot` sau slot hỏng.

### 2. Kiểm thử build & nạp thực tế trên kit STM32F429I-DISC1
1. **Generate Code & Build**:
   - Chạy *Generate Code (F4)* trong TouchGFX Designer 4.27.0 (hoặc `tgfx.exe generate` + `tgfx.exe compile -s` / `tgfx.exe compile -t`).
   - Build không lỗi trong STM32CubeIDE (đã kiểm tra build target ARM GCC `target.elf`: `FLASH = 203,936 B / 1920 KB (10.37%)`, hoàn toàn nằm dưới vùng `0x081E0000`).
2. **Test lần đầu khởi động (Full Chip Erase)**:
   - Nạp lên kit → màn hình tự vào `REGISTER NEW`.
   - Vẽ 3 điểm → bị từ chối (`At least 4 dots`).
   - Vẽ mẫu chữ Z (`0-1-2-4-6-7-8`) → chuyển sang `CONFIRM PATTERN` → vẽ sai bị báo lỗi → vẽ đúng báo `SAVED!` và sau 2s chuyển sang `LOCKED`.
3. **Test mở khóa & tự khóa lại**:
   - Vẽ đúng mẫu → màn hình xanh `UNLOCKED!`, LED `LD3` sáng, đếm ngược và tự quay về `LOCKED` sau đúng 5 giây.
4. **Test khóa chờ 15s khi nhập sai 5 lần**:
   - Nhập sai 5 lần liên tiếp → LED `LD4` nhấp nháy, màn hình đếm ngược từ 15s về 0s, không nhận pattern trong lúc khóa chờ.
5. **Test giữ nút USER (`PA0`) 3 giây & lưu trữ vĩnh viễn**:
   - Nhấn thả `PA0` < 3s (vd 1.5s) → thanh progress chạy rồi biến mất, không đổi trạng thái.
   - Nhấn giữ `PA0` đủ 3s → vào `REGISTER NEW`, đăng ký mẫu mới khác mẫu cũ.
   - Rút nguồn (hoặc nhấn nút RESET đen B2) → bật lại → xác nhận mẫu mới mở khóa được, mẫu cũ bị từ chối.
