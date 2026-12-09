#pragma once
#include <stdint.h>

// Bộ nút logic kiểu tay cầm 8-bit: D-pad + A/B + START/SELECT.
// Muốn thêm nút: thêm vào enum (trước BTN_COUNT), thêm chân trong config.h
// và một dòng trong bảng kPins ở input.cpp. Tối đa 16 nút (uint16_t).
enum Button : uint8_t {
    BTN_UP,
    BTN_DOWN,
    BTN_LEFT,
    BTN_RIGHT,
    BTN_A,
    BTN_B,
    BTN_START,
    BTN_SELECT,
    BTN_COUNT
};

constexpr uint16_t btnMask(Button b) { return static_cast<uint16_t>(1u << b); }

struct InputState {
    uint16_t held = 0;       // nút đang giữ
    uint16_t pressed = 0;    // vừa nhấn kể từ lần poll trước (không bị mất)
    uint16_t released = 0;   // vừa nhả kể từ lần poll trước
    uint16_t joyX = 2048;    // ADC thô, 0..4095
    uint16_t joyY = 2048;

    bool isHeld(Button b) const { return (held & btnMask(b)) != 0; }
    bool wasPressed(Button b) const { return (pressed & btnMask(b)) != 0; }
    bool wasReleased(Button b) const { return (released & btnMask(b)) != 0; }
};

void inputBegin();                 // cấu hình chân, gọi một lần trong setup()
void inputPoll(InputState &out);   // game task gọi mỗi tick; xóa các cạnh đã tích lũy
