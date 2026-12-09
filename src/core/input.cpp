#include "core/input.h"

#include <Arduino.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "config.h"
#include "core/debounce.h"
#include "core/tasks.h"

namespace {
// Bảng nút -> chân. Thứ tự PHẢI khớp enum Button.
const int kPins[BTN_COUNT] = {
    PIN_BTN_UP, PIN_BTN_DOWN, PIN_BTN_LEFT, PIN_BTN_RIGHT,
    PIN_BTN_A,  PIN_BTN_B,    PIN_BTN_START, PIN_BTN_SELECT,
};

// Trạng thái chia sẻ giữa inputTask (ghi) và gameTask (đọc), bảo vệ bằng spinlock.
// Không dùng queue một phần tử kiểu "mailbox": xQueueOverwrite sẽ ghi đè và làm
// MẤT cạnh nhấn nếu inputTask chạy 2 lần giữa hai tick của game (200 Hz so với 60 Hz).
// Ở đây cạnh được cộng dồn (OR) và chỉ xóa khi game đã đọc.
portMUX_TYPE gLock = portMUX_INITIALIZER_UNLOCKED;
InputState gShared;
Debounce gDebounce[BTN_COUNT];

bool joyWantsButton(Button b, uint16_t x, uint16_t y) {
    if (!JOY_AS_DPAD) return false;
    const bool xLow  = x < JOY_DPAD_LOW,  xHigh = x > JOY_DPAD_HIGH;
    const bool yLow  = y < JOY_DPAD_LOW,  yHigh = y > JOY_DPAD_HIGH;
    switch (b) {
        case BTN_UP:    return JOY_INVERT_Y ? yHigh : yLow;
        case BTN_DOWN:  return JOY_INVERT_Y ? yLow : yHigh;
        case BTN_LEFT:  return JOY_INVERT_X ? xHigh : xLow;
        case BTN_RIGHT: return JOY_INVERT_X ? xLow : xHigh;
        default:        return false;
    }
}

bool readButtonRaw(Button b) {
    const int pin = kPins[b];
    return pin >= 0 && digitalRead(pin) == LOW;   // nhấn = nối GND
}
}  // namespace

void inputBegin() {
    analogReadResolution(ADC_BITS);
    for (uint8_t i = 0; i < BTN_COUNT; ++i) {
        if (kPins[i] >= 0) pinMode(kPins[i], INPUT_PULLUP);
    }
    if (JOYSTICK_X >= 0) pinMode(JOYSTICK_X, INPUT);
    if (JOYSTICK_Y >= 0) pinMode(JOYSTICK_Y, INPUT);
}

void inputPoll(InputState &out) {
    portENTER_CRITICAL(&gLock);
    out = gShared;
    gShared.pressed = 0;
    gShared.released = 0;
    portEXIT_CRITICAL(&gLock);
}

void inputTask(void * /*parameter*/) {
    TickType_t lastWake = xTaskGetTickCount();
    for (;;) {
        const uint16_t joyX = JOYSTICK_X >= 0 ? static_cast<uint16_t>(analogRead(JOYSTICK_X)) : 2048;
        const uint16_t joyY = JOYSTICK_Y >= 0 ? static_cast<uint16_t>(analogRead(JOYSTICK_Y)) : 2048;

        uint16_t held = 0, pressedNow = 0, releasedNow = 0;
        for (uint8_t i = 0; i < BTN_COUNT; ++i) {
            const Button b = static_cast<Button>(i);
            const bool raw = readButtonRaw(b) || joyWantsButton(b, joyX, joyY);
            const int8_t edge = gDebounce[i].update(raw, DEBOUNCE_SAMPLES);
            if (edge > 0) pressedNow |= btnMask(b);
            if (edge < 0) releasedNow |= btnMask(b);
            if (gDebounce[i].stable) held |= btnMask(b);
        }

        portENTER_CRITICAL(&gLock);
        gShared.held = held;
        gShared.pressed |= pressedNow;
        gShared.released |= releasedNow;
        gShared.joyX = joyX;
        gShared.joyY = joyY;
        portEXIT_CRITICAL(&gLock);

        vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(INPUT_PERIOD_MS));
    }
}
