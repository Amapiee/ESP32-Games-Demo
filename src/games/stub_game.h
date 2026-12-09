#pragma once
#include "core/game.h"
#include "core/gfx8.h"

// Băng game giữ chỗ: hiện tên và "COMING SOON". Dùng để thử menu trước khi có game thật.
// Dấu hỏi 16x16
static const uint8_t ICON_UNKNOWN[32] PROGMEM = {
    0x00, 0x00, 0x00, 0x00, 0x07, 0xE0, 0x0C, 0x30,
    0x18, 0x18, 0x18, 0x18, 0x00, 0x30, 0x00, 0x60,
    0x00, 0xC0, 0x01, 0x80, 0x01, 0x80, 0x01, 0x80,
    0x00, 0x00, 0x01, 0x80, 0x01, 0x80, 0x00, 0x00,
};

class StubGame : public Game {
public:
    StubGame(const char *id, const char *name) : id_(id), name_(name) {}

    const char *id() const override { return id_; }
    const char *name() const override { return name_; }
    const uint8_t *icon() const override { return ICON_UNKNOWN; }

    void enter() override {}
    void update(const InputState & /*in*/, float /*dt*/) override {}
    void draw(Adafruit_GFX &g) const override {
        printCentered(g, 20, name_);
        printCentered(g, 34, "COMING SOON");
    }

private:
    const char *id_;
    const char *name_;
};
