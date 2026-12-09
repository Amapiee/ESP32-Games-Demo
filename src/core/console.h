#pragma once
#include <Adafruit_GFX.h>
#include <stdint.h>

#include "core/game.h"
#include "core/input.h"

// "Hệ điều hành" của máy: menu chọn băng, tạm dừng, màn Options.
// Lớp này KHÔNG phụ thuộc FreeRTOS hay phần cứng, nên chạy và test được trên PC.
// Luồng: gameTask gọi update() và renderTask gọi draw(), cả hai dưới một mutex.
class Console {
public:
    enum class Screen : uint8_t { Menu, Playing, Pause, Settings };

    void begin();                                      // nạp cài đặt và game chơi gần nhất
    uint32_t update(const InputState &in, float dt);   // trả về bitmask EVT_*
    void draw(Adafruit_GFX &g) const;

    Screen screen() const { return screen_; }
    uint8_t menuIndex() const { return menuIndex_; }
    Game *activeGame() const { return active_; }

private:
    uint32_t updateMenu(const InputState &in);
    uint32_t updatePlaying(const InputState &in, float dt);
    uint32_t updatePause(const InputState &in);
    uint32_t updateSettings(const InputState &in);

    void launch(uint8_t index);
    void quitToMenu();

    void drawMenu(Adafruit_GFX &g) const;
    void drawPause(Adafruit_GFX &g) const;
    void drawSettings(Adafruit_GFX &g) const;

    Screen screen_ = Screen::Menu;
    uint8_t menuIndex_ = 0;
    uint8_t pauseIndex_ = 0;
    uint8_t settingIndex_ = 0;
    float comboSeconds_ = 0.0f;    // thời gian giữ START+SELECT
    Game *active_ = nullptr;
};
