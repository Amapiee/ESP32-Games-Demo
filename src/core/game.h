#pragma once
#include <stdint.h>
#include <Adafruit_GFX.h>

#include "core/input.h"

// Một cài đặt người chơi chỉnh được. Console vẽ màn hình Options và lưu/nạp
// vào NVS hoàn toàn tự động, game chỉ việc khai báo.
struct Setting {
    const char *name;           // tối đa 12 ký tự
    int16_t value;              // giá trị hiện tại (console đọc/ghi)
    int16_t minValue;
    int16_t maxValue;
    int16_t step;               // >= 1
    const char *const *labels;  // nullptr: hiển thị số; ngược lại labels[(value-min)/step]
};

// "Băng game" (cartridge). Mỗi game kế thừa lớp này và đăng ký MỘT dòng trong
// core/registry.cpp. Quy tắc:
//  - update() và draw() chạy dưới cùng một mutex, không bao giờ chạy song song.
//  - Không dùng new/malloc, không Serial.print, không delay trong update()/draw().
//  - draw() chỉ vẽ lên canvas đã xóa sẵn, không gọi display().
class Game {
public:
    virtual ~Game() {}

    virtual const char *id() const = 0;      // <= 8 ký tự, duy nhất (khóa lưu NVS)
    virtual const char *name() const = 0;    // <= 14 ký tự, hiện trong menu
    virtual const uint8_t *icon() const { return nullptr; }   // bitmap 16x16 (32 byte)

    virtual void enter() = 0;                // bắt đầu ván mới (giữ nguyên cài đặt)
    virtual void update(const InputState &in, float dt) = 0;
    virtual void draw(Adafruit_GFX &g) const = 0;

    virtual uint8_t settingCount() const { return 0; }
    virtual Setting *setting(uint8_t /*index*/) { return nullptr; }
    virtual void onSettingChanged() {}       // gọi sau khi nạp hoặc người chơi đổi cài đặt

    // Console gọi sau mỗi update() để lấy sự kiện (LED, âm thanh...).
    uint32_t takeEvents() {
        const uint32_t e = events_;
        events_ = 0;
        return e;
    }

protected:
    void emit(uint32_t eventBits) { events_ |= eventBits; }

private:
    uint32_t events_ = 0;
};
