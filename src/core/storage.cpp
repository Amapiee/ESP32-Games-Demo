#include "core/storage.h"

#include <Preferences.h>
#include <stdio.h>

namespace {
constexpr const char *NAMESPACE = "esp8bit";   // <= 15 ký tự

// Khóa NVS tối đa 15 ký tự: "<id>_<chỉ số>", id <= 8 ký tự nên luôn vừa.
void makeKey(char *buf, size_t n, const Game &g, uint8_t i) {
    snprintf(buf, n, "%s_%u", g.id(), static_cast<unsigned>(i));
}

int16_t clampTo(int16_t v, int16_t lo, int16_t hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
}  // namespace

void storageLoad(Game &g) {
    Preferences prefs;
    // Chế độ chỉ đọc sẽ thất bại nếu namespace chưa tồn tại (lần chạy đầu): giữ mặc định.
    if (!prefs.begin(NAMESPACE, true)) return;
    for (uint8_t i = 0; i < g.settingCount(); ++i) {
        Setting *s = g.setting(i);
        if (s == nullptr) continue;
        char key[16];
        makeKey(key, sizeof key, g, i);
        s->value = clampTo(prefs.getShort(key, s->value), s->minValue, s->maxValue);
    }
    prefs.end();
}

void storageSave(Game &g) {
    Preferences prefs;
    if (!prefs.begin(NAMESPACE, false)) return;
    for (uint8_t i = 0; i < g.settingCount(); ++i) {
        const Setting *s = g.setting(i);
        if (s == nullptr) continue;
        char key[16];
        makeKey(key, sizeof key, g, i);
        prefs.putShort(key, s->value);
    }
    prefs.end();
}

uint8_t storageLoadLastGame() {
    Preferences prefs;
    if (!prefs.begin(NAMESPACE, true)) return 0;
    const uint8_t v = prefs.getUChar("last", 0);
    prefs.end();
    return v;
}

void storageSaveLastGame(uint8_t index) {
    Preferences prefs;
    if (!prefs.begin(NAMESPACE, false)) return;
    prefs.putUChar("last", index);
    prefs.end();
}
