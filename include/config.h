#pragma once

#include <stdint.h>

#include "controller.h"

// Hardware: ESP32-WROOM / PlatformIO board esp32dev.
constexpr int OLED_SDA = 21;
constexpr int OLED_SCL = 22;
constexpr uint8_t OLED_ADDRESS = 0x3C;
constexpr int JOYSTICK_Y = 35;  // ADC1
constexpr int LED_PIN = 4;
constexpr int BTN_A_PIN = 27;
constexpr int BTN_START_PIN = 23;
constexpr int BTN_SELECT_PIN = 25;

constexpr int SCREEN_W = 128;
constexpr int SCREEN_H = 64;
constexpr int FRAME_BYTES = SCREEN_W * SCREEN_H / 8;

constexpr int ADC_BITS = 12;
constexpr float ADC_MAX_VALUE = 4095.0f;
// Joystick deadzone around center for digital Up/Down.
constexpr uint16_t ADC_AXIS_LOW = 1200;
constexpr uint16_t ADC_AXIS_HIGH = 2895;

// Declarative controller map. Set pin to -1 / Unbound to reserve a button.
constexpr ButtonBinding kButtonBindings[] = {
    {ButtonId::Up, JOYSTICK_Y, ButtonSource::AnalogAxisYLow},
    {ButtonId::Down, JOYSTICK_Y, ButtonSource::AnalogAxisYHigh},
    {ButtonId::Left, -1, ButtonSource::Unbound},
    {ButtonId::Right, -1, ButtonSource::Unbound},
    {ButtonId::A, BTN_A_PIN, ButtonSource::DigitalPullup},
    {ButtonId::B, -1, ButtonSource::Unbound},
    {ButtonId::Start, BTN_START_PIN, ButtonSource::DigitalPullup},
    {ButtonId::Select, BTN_SELECT_PIN, ButtonSource::DigitalPullup},
};
constexpr int kButtonBindingCount =
    static_cast<int>(sizeof(kButtonBindings) / sizeof(kButtonBindings[0]));

constexpr uint32_t BUTTON_DEBOUNCE_MS = 20;

// Timing. OLED transfer time is additional to RENDER_DELAY_MS.
constexpr uint32_t INPUT_PERIOD_MS = 10;
constexpr uint32_t GAME_PERIOD_MS = 16;
constexpr uint32_t RENDER_DELAY_MS = 33;
constexpr uint32_t RENDER_WAIT_MS = 100;
constexpr float GAME_DT_SECONDS = GAME_PERIOD_MS / 1000.0f;

// ESP-IDF task stack sizes are in bytes.
constexpr uint32_t INPUT_STACK_BYTES = 2048;
constexpr uint32_t GAME_STACK_BYTES = 4096;
constexpr uint32_t DISPLAY_STACK_BYTES = 4096;
constexpr int INPUT_PRIORITY = 2;
constexpr int GAME_PRIORITY = 3;
constexpr int DISPLAY_PRIORITY = 1;
constexpr int INPUT_CORE = 1;
constexpr int GAME_CORE = 1;
constexpr int DISPLAY_CORE = 0;
