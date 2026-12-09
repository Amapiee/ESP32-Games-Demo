#pragma once
#include <stdint.h>

// =====================================================================
//  config.h - cấu hình PHẦN CỨNG và TASK của máy. Không chứa luật game:
//  hằng số riêng của từng game nằm trong file của game đó (games/*.cpp).
// =====================================================================

// ---------- Màn hình OLED (SSD1306, I2C) ----------
constexpr int     SCREEN_W     = 128;
constexpr int     SCREEN_H     = 64;
constexpr int     OLED_SDA     = 21;
constexpr int     OLED_SCL     = 22;
constexpr uint8_t OLED_ADDRESS = 0x3C;

// ---------- Nút bấm: nối nút xuống GND (dùng INPUT_PULLUP) ----------
// -1 = chưa gắn nút đó. Tránh GPIO 0/2/12/15 (strapping), 6..11 (flash),
// và 34..39 (chỉ là chân vào, KHÔNG có pull-up nội).
// Các số dưới đây chỉ là ví dụ, hãy sửa cho khớp mạch của bạn.
constexpr int PIN_BTN_UP     = 16;
constexpr int PIN_BTN_DOWN   = 17;
constexpr int PIN_BTN_LEFT   = 18;
constexpr int PIN_BTN_RIGHT  = 19;
constexpr int PIN_BTN_A      = 23;
constexpr int PIN_BTN_B      = 25;
constexpr int PIN_BTN_START  = 26;
constexpr int PIN_BTN_SELECT = 27;

// ---------- Joystick analog: dùng ADC1 (GPIO32..39) ----------
// ADC2 không đọc được khi Wi-Fi/ESP-NOW chạy, nên đừng dùng cho joystick.
constexpr int JOYSTICK_X = 35;     // -1 nếu không có trục X
constexpr int JOYSTICK_Y = 34;
constexpr int ADC_BITS   = 12;
constexpr float ADC_MAX_VALUE = 4095.0f;   // (1 << ADC_BITS) - 1

// Cho phép joystick đóng vai D-pad để điều hướng menu.
// Mặc định TẮT: nếu joystick chưa nối, chân ADC nổi sẽ tạo nhấn giả liên tục.
constexpr bool JOY_AS_DPAD   = false;
constexpr int  JOY_DPAD_LOW  = 1000;
constexpr int  JOY_DPAD_HIGH = 3095;
constexpr bool JOY_INVERT_X  = false;
constexpr bool JOY_INVERT_Y  = false;

// ---------- LED phản hồi ----------
constexpr int LED_PIN = 2;

// ---------- Thời gian ----------
// vTaskDelayUntil chỉ chính xác theo tick của FreeRTOS. Arduino-ESP32 mặc định
// tick = 1 ms nên 16 ms ~ 60 Hz là đạt. Nếu tick của bạn là 10 ms thì không.
constexpr uint32_t GAME_PERIOD_MS   = 16;    // ~60 Hz, 16 ms/khung
constexpr float    GAME_DT_SECONDS  = GAME_PERIOD_MS / 1000.0f;
constexpr uint32_t INPUT_PERIOD_MS  = 5;     // quét nút 200 Hz
constexpr uint8_t  DEBOUNCE_SAMPLES = 4;     // 4 x 5 ms = 20 ms chống dội
constexpr uint32_t RENDER_PERIOD_MS = 33;    // ~30 khung/s (I2C 400 kHz mất ~23 ms/khung)

// ---------- Task: ngăn xếp (byte), độ ưu tiên, lõi ----------
constexpr uint32_t INPUT_STACK_BYTES    = 2048;
constexpr uint32_t GAME_STACK_BYTES     = 6144;  // có gọi NVS khi lưu cài đặt
constexpr uint32_t DISPLAY_STACK_BYTES  = 4096;
constexpr uint32_t FEEDBACK_STACK_BYTES = 2048;

constexpr int INPUT_PRIORITY    = 4;   // việc rất ngắn, phải lấy mẫu đúng nhịp
constexpr int GAME_PRIORITY     = 3;
constexpr int DISPLAY_PRIORITY  = 2;
constexpr int FEEDBACK_PRIORITY = 1;

// Lõi 0 là nơi Wi-Fi chạy khi sau này thêm ESP-NOW, nên đặt game (nhạy với
// jitter) ở lõi 1 cùng loopTask của Arduino (loopTask chỉ ngủ).
constexpr int INPUT_CORE    = 0;
constexpr int GAME_CORE     = 1;
constexpr int DISPLAY_CORE  = 0;
constexpr int FEEDBACK_CORE = 0;
