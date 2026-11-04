#include "input.h"

#include <Arduino.h>
#include "freertos/task.h"

#include "config.h"
#include "controller.h"

namespace {

struct DebounceSlot {
    bool stableHeld = false;
    bool lastRaw = false;
    unsigned long lastChangeMs = 0;
};

DebounceSlot slots[kButtonCount]{};

bool readRaw(const ButtonBinding &b, uint16_t axisY) {
    switch (b.source) {
        case ButtonSource::DigitalPullup:
            if (b.pin < 0) {
                return false;
            }
            return digitalRead(b.pin) == LOW;
        case ButtonSource::AnalogAxisYLow:
            return axisY < ADC_AXIS_LOW;
        case ButtonSource::AnalogAxisYHigh:
            return axisY > ADC_AXIS_HIGH;
        case ButtonSource::Unbound:
        default:
            return false;
    }
}

void sampleController(ControllerState &out) {
    const uint16_t axisY = analogRead(JOYSTICK_Y);
    const unsigned long now = millis();

    for (int i = 0; i < kButtonCount; ++i) {
        out.held[i] = false;
        out.pressed[i] = false;
        out.released[i] = false;
    }

    for (int i = 0; i < kButtonBindingCount; ++i) {
        const ButtonBinding &b = kButtonBindings[i];
        const int idx = static_cast<int>(b.id);
        if (idx < 0 || idx >= kButtonCount) {
            continue;
        }

        const bool raw = readRaw(b, axisY);
        DebounceSlot &slot = slots[idx];
        if (raw != slot.lastRaw) {
            slot.lastChangeMs = now;
            slot.lastRaw = raw;
        }
        if ((now - slot.lastChangeMs) >= BUTTON_DEBOUNCE_MS) {
            if (raw != slot.stableHeld) {
                slot.stableHeld = raw;
                if (raw) {
                    out.pressed[idx] = true;
                } else {
                    out.released[idx] = true;
                }
            }
        }
        out.held[idx] = slot.stableHeld;
    }

    out.rawAxisY = axisY;
    out.moveX = 0;
    if (out.held[static_cast<int>(ButtonId::Left)]) {
        out.moveX = -1;
    } else if (out.held[static_cast<int>(ButtonId::Right)]) {
        out.moveX = 1;
    }
    out.moveY = 0;
    if (out.held[static_cast<int>(ButtonId::Up)]) {
        out.moveY = -1;
    } else if (out.held[static_cast<int>(ButtonId::Down)]) {
        out.moveY = 1;
    }
}

}  // namespace

void inputBegin() {
    analogReadResolution(ADC_BITS);
    pinMode(JOYSTICK_Y, INPUT);

    for (int i = 0; i < kButtonBindingCount; ++i) {
        const ButtonBinding &b = kButtonBindings[i];
        if (b.source == ButtonSource::DigitalPullup && b.pin >= 0) {
            pinMode(b.pin, INPUT_PULLUP);
        }
    }
}

void inputTask(void *parameter) {
    const auto *context = static_cast<const InputTaskContext *>(parameter);
    ControllerState state{};
    for (;;) {
        sampleController(state);
        xQueueOverwrite(context->inputQueue, &state);
        vTaskDelay(pdMS_TO_TICKS(INPUT_PERIOD_MS));
    }
}
