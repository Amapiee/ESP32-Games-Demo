#pragma once

#include <stdint.h>

// Virtual NES/Game-Boy style pad. Games never read GPIO/ADC directly.
enum class ButtonId : uint8_t {
    Up = 0,
    Down,
    Left,
    Right,
    A,
    B,
    Start,
    Select,
    Count
};

constexpr int kButtonCount = static_cast<int>(ButtonId::Count);

struct ControllerState {
    bool held[kButtonCount];
    bool pressed[kButtonCount];   // rising edge this sample
    bool released[kButtonCount];  // falling edge this sample
    int8_t moveX;                 // -1..1 from Left/Right
    int8_t moveY;                 // -1..1 from Up/Down
    uint16_t rawAxisY;            // raw ADC for analog-feel games (Pong)
};

enum class ButtonSource : uint8_t {
    Unbound = 0,
    DigitalPullup,   // active LOW
    AnalogAxisYLow,  // pressed when ADC below low threshold (Up)
    AnalogAxisYHigh  // pressed when ADC above high threshold (Down)
};

struct ButtonBinding {
    ButtonId id;
    int pin;  // GPIO, or axis pin for analog sources; -1 if Unbound
    ButtonSource source;
};

inline bool controllerHeld(const ControllerState &c, ButtonId id) {
    return c.held[static_cast<int>(id)];
}

inline bool controllerPressed(const ControllerState &c, ButtonId id) {
    return c.pressed[static_cast<int>(id)];
}

inline bool controllerReleased(const ControllerState &c, ButtonId id) {
    return c.released[static_cast<int>(id)];
}
