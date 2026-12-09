# ESP-8BIT: máy chơi game nhiều "băng" trên ESP32

Chuyển từ ESP-PONG (một game) sang **một cái máy, nhiều băng game**, theo cách các hãng làm máy
cầm tay thập niên 90: **máy** lo nút bấm, màn hình, menu, lưu điểm; **băng** chỉ chứa luật chơi.
Thêm một game không phải sửa máy.

## 1. Cấu trúc thư mục

```
src/
├── main.cpp              khởi tạo, tạo 4 task
├── config.h              chân, thời gian, task (phần cứng; KHÔNG chứa luật game)
├── core/                 "máy"
│   ├── game.h            giao diện Game ("băng") và Setting
│   ├── registry.cpp      DANH SÁCH BĂNG: thêm game = thêm 1 dòng ở đây
│   ├── console.*         menu, tạm dừng, Options, tổ hợp phím (thuần logic, test được trên PC)
│   ├── input.*           nút logic + joystick, chống dội, không mất cạnh nhấn
│   ├── display.cpp       renderTask: vẽ rồi đẩy khung hình ra OLED
│   ├── runner.cpp        gameTask: vòng lặp cố định 60 Hz
│   ├── feedback.cpp      LED theo sự kiện (chỗ gắn buzzer sau này)
│   ├── storage.*         lưu cài đặt vào NVS
│   ├── events.h, debounce.h, gfx8.h, tasks.h
└── games/                "băng"
    ├── pong.*            Pong đã chuyển sang giao diện Game
    └── stub_game.h       băng giữ chỗ (SNAKE, BREAKOUT) để thử menu
host_test/                test chạy trên PC (không cần board)
```

## 2. Luồng dữ liệu và task

```
 nút + joystick ──► inputTask (5 ms, ưu tiên 4, lõi 0)
                        │  chống dội, cộng dồn cạnh nhấn/nhả
                        ▼  (spinlock)
                     inputPoll()
                        │
                    gameTask (16 ms ≈ 60 Hz, ưu tiên 3, lõi 1)
                        │  mutex ──► Console::update ──► Game::update
                        │                                   └─ phát sự kiện EVT_*
                        ├── event group ──► feedbackTask (LED, ưu tiên 1)
                    renderTask (33 ms, ưu tiên 2, lõi 0)
                        mutex ──► Console::draw ──► Game::draw   (vẽ vào RAM, nhanh)
                        ngoài mutex ──► display.display()        (đẩy 1 KB qua I2C, ~23 ms)
```

Vì sao thiết kế thế này (đây là chỗ FreeRTOS có tác dụng thật):

| Quyết định | Lý do |
|---|---|
| **Mutex** bảo vệ Console, thay cho queue gửi bản sao GameState | Mỗi game có trạng thái kích thước khác nhau nên không gửi bản sao qua queue một kiểu được. Mutex của FreeRTOS có kế thừa độ ưu tiên nên tránh đảo ngược ưu tiên. |
| `display.display()` làm **ngoài** mutex | Đẩy I2C mất ~23 ms. Nếu giữ mutex thì gameTask bị chặn gần 1.5 khung hình. |
| Input cộng dồn cạnh bằng spinlock, không dùng queue "mailbox" | `xQueueOverwrite` ghi đè: inputTask chạy 200 Hz, gameTask 60 Hz, nên cạnh nhấn nằm giữa hai lần đọc sẽ **bị mất**. Cộng dồn (OR) và chỉ xóa khi game đã đọc thì không mất. |
| `vTaskDelayUntil` cho gameTask, inputTask, renderTask | Tính mốc thức dậy từ lần trước nên không trôi nhịp, `dt` cố định luôn đúng. |
| Event group cho LED | Game không gọi `digitalWrite` hay `Serial`; việc chậm (nháy LED bằng delay) nằm ở task riêng. |
| Game ở lõi 1, render và input ở lõi 0 | Khi thêm ESP-NOW, Wi-Fi chạy ở lõi 0; game (nhạy jitter) tránh được. |

## 3. Nút bấm (khai báo input)

Nút logic kiểu tay cầm: `BTN_UP, DOWN, LEFT, RIGHT, A, B, START, SELECT` (enum `Button` trong `core/input.h`).
Chân khai báo trong `config.h` (`-1` = chưa gắn). Game đọc qua `InputState`:

```cpp
in.isHeld(BTN_A)       // đang giữ
in.wasPressed(BTN_A)   // vừa nhấn (không bao giờ mất, dù game chậm một khung)
in.wasReleased(BTN_A)
in.joyX, in.joyY       // ADC thô 0..4095
```

**Thêm nút mới**: thêm vào enum (trước `BTN_COUNT`), thêm một hằng chân trong `config.h`, thêm một phần tử vào bảng
`kPins` trong `input.cpp` (cùng thứ tự). Tối đa 16 nút. Đặt `JOY_AS_DPAD = true` để joystick điều hướng menu
(mặc định tắt vì chân ADC nổi sẽ tạo nhấn giả).

Quy ước hệ thống (không game nào phải xử lý):

| Ở đâu | Phím | Việc |
|---|---|---|
| Menu | UP/DOWN hoặc LEFT/RIGHT, A hoặc START | chọn băng, vào chơi |
| Đang chơi | START | tạm dừng |
| Tạm dừng | UP/DOWN, A; B hoặc START | RESUME / OPTIONS / QUIT; quay lại chơi |
| Options | UP/DOWN chọn, LEFT/RIGHT đổi, A tăng và quay vòng, B hoặc START thoát (và lưu) | |
| Bất kỳ đâu | giữ START+SELECT 1 giây | về menu |

## 4. Thêm một game mới (5 bước)

1. Tạo `games/snake.h/.cpp`, kế thừa `Game`.
2. Triển khai `id()` (≤ 8 ký tự, duy nhất), `name()` (≤ 14 ký tự), `enter()`, `update()`, `draw()`.
3. (Tùy chọn) `icon()` trả bitmap 16x16 (32 byte, xem `ICON_PONG`).
4. (Tùy chọn) Khai báo cài đặt: `settingCount()` và `setting(i)`. Console tự vẽ màn Options và tự lưu/nạp NVS.
5. Trong `core/registry.cpp`: khai báo đối tượng tĩnh và thêm `&snake` vào `kGames[]`.

```cpp
class SnakeGame : public Game {
public:
    const char *id() const override { return "snake"; }
    const char *name() const override { return "SNAKE"; }
    void enter() override { /* đặt lại ván; cài đặt giữ nguyên */ }
    void update(const InputState &in, float dt) override {
        if (in.wasPressed(BTN_LEFT)) { /* rẽ trái */ }
        // emit(EVT_SCORE) khi ăn mồi
    }
    void draw(Adafruit_GFX &g) const override { /* vẽ vào canvas đã xóa */ }
};
```

Quy tắc cho game: không `new/malloc`, không `Serial.print`, không `delay` trong `update()/draw()`;
không gọi `display()`; mỗi `draw()` tự đặt lại cỡ chữ và màu nếu đổi. `update()` và `draw()` không bao giờ chạy song song.

## 5. Những chỗ BẠN phải đối chiếu (mình không có file gốc)

Các file `config.h`, `game_types.h`, `display.h`, `game.h`, `input.h`, `network.h` không được gửi, nên:

- **Chân GPIO** trong `config.h` (nút, joystick, LED, OLED) chỉ là ví dụ. Sửa cho khớp mạch của bạn.
- **Hằng số Pong** (`PADDLE_*`, `AI_SPEED`, `SERVE_*`...) mình đặt giá trị hợp lý cho màn 128x64. Hãy chép giá trị thật
  từ `config.h` cũ của bạn vào đầu `games/pong.cpp`.
- `network.h/.cpp`: giữ nguyên bản của bạn, `main.cpp` vẫn gọi `networkBegin()`.
- **Xóa các file cũ** ở thư mục gốc `src/`: `display.*`, `game.*`, `input.*`, `game_types.h`, `config.h` cũ.
- Framework phải là `arduino` (xem `platformio.ini.example`). Arduino-ESP32 mặc định tick 1 ms nên 16 ms ≈ 60 Hz đạt.

## 6. Lỗi trong code cũ đã được xử lý

- `input.cpp` thiếu một dấu `}` đóng hàm `inputTask` nên không biên dịch được.
- Nút chuyển chế độ in "Toggle Game Mode!" **liên tục** khi giữ (kiểm tra theo mức, không theo cạnh).
- `LED_PIN` được bật khi ghi điểm nhưng không bao giờ tắt.
- `Serial.println` và `digitalWrite` nằm trong vòng cập nhật vật lý 60 Hz (I/O chặn trong đường thời gian thực).
- Queue "mailbox" cho input sẽ làm mất cạnh nhấn nút khi nhiều nút được thêm vào.

## 7. Kiểm tra đã làm và chưa làm

Đã làm (trên PC, bằng stub Arduino/FreeRTOS): biên dịch sạch với `-Wall -Wextra -Wpedantic` ở C++11 và C++17;
77 kiểm tra logic (điều hướng menu, tạm dừng, Options, lưu/nạp NVS và kẹp giá trị hỏng, tổ hợp START+SELECT,
chống dội, bất biến vật lý Pong, va chạm vợt, cuộn menu 8 băng và Options 6 mục, chữ không tràn màn hình), cả khi bật ASan/UBSan.
Chạy lại bằng `sh host_test/run_tests.sh`.

**Chưa làm**: chưa biên dịch với toolchain Arduino-ESP32 thật và chưa chạy trên board. Stub chỉ khớp những hàm
mình dùng. Hãy đo `uxTaskGetStackHighWaterMark` của từng task và jitter của gameTask khi chạy thật (`GAME_STACK_BYTES`
= 6144 là ước lượng vì Console gọi NVS khi rời Options; lưu NVS có thể gây một khung giật nhẹ).

## 8. Hướng mở rộng tiếp theo

- **Hai người qua ESP-NOW**: game chỉ đọc `InputState`, nên input từ xa có thể được đóng gói thành một `InputState`
  thứ hai. Cần mở rộng `update(in1, in2, dt)` và đưa callback ESP-NOW vào queue thay vì xử lý trong callback.
- **Âm thanh**: xử lý thêm các bit `EVT_*` trong `feedbackTask` (dùng LEDC cho buzzer).
- **Sprite 8x8 / tile** trong `gfx8.h`; độ tương phản OLED như một cài đặt cấp máy.
- **Pong**: bản gốc không đổi góc hay tốc độ khi bóng chạm vợt, nên khi hai bên đều bắt kịp, cuộc đánh có thể kéo dài
  vô hạn (test cho thấy 47 lần chạm liên tiếp không ai ghi điểm). Có thể thêm một cài đặt "SPIN" (đổi góc theo điểm chạm vợt).
