// Test khả năng mở rộng: registry riêng với 8 băng và một game có 6 cài đặt,
// kiểm tra cuộn menu/options, khóa NVS và việc thêm game không đụng tới console.cpp.
#include <stdio.h>
#include <string>

#include "Adafruit_SSD1306.h"
#include "Preferences.h"
#include "config.h"
#include "core/console.h"
#include "core/events.h"
#include "core/gfx8.h"
#include "core/registry.h"
#include "core/storage.h"
#include "games/stub_game.h"

static int gFail = 0, gPass = 0;
#define CHECK(cond) do { if (cond) ++gPass; else { ++gFail; printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)

class ManyGame : public Game {
public:
    ManyGame() : s_{{"OPT A", 0, 0, 9, 1, nullptr}, {"OPT B", 1, 0, 9, 1, nullptr}, {"OPT C", 2, 0, 9, 1, nullptr},
                    {"OPT D", 3, 0, 9, 1, nullptr}, {"OPT E", 4, 0, 9, 1, nullptr}, {"OPT F", 5, 0, 9, 1, nullptr}} {}
    const char *id() const override { return "manyset"; }
    const char *name() const override { return "MANY OPTIONS"; }
    void enter() override { entered++; }
    void update(const InputState &, float) override {}
    void draw(Adafruit_GFX &g) const override { printCentered(g, 30, "MANY"); }
    uint8_t settingCount() const override { return 6; }
    Setting *setting(uint8_t i) override { return i < 6 ? &s_[i] : nullptr; }
    int entered = 0;
private:
    Setting s_[6];
};

static StubGame g0("g0", "ALPHA"), g1("g1", "BRAVO"), g2("g2", "CHARLIE"), g3("g3", "DELTA"),
                g4("g4", "ECHO"), g5("g5", "FOXTROT"), g6("g6", "GOLF");
static ManyGame many;
static Game *const kAll[] = {&g0, &g1, &g2, &g3, &g4, &g5, &g6, &many};

uint8_t gameCount() { return sizeof(kAll) / sizeof(kAll[0]); }
Game *gameAt(uint8_t i) { return i < gameCount() ? kAll[i] : nullptr; }

static InputState P(Button b) { InputState s; s.pressed = btnMask(b); s.held = btnMask(b); return s; }
static bool hasText(const Adafruit_SSD1306 &d, const char *t) { for (auto &r : d.runs()) if (r.text == t) return true; return false; }
static bool fits(const Adafruit_SSD1306 &d) {
    for (auto &r : d.runs()) {
        int w = (int)r.text.size() * 6 * r.size;
        if (r.x < 0 || r.y < 0 || r.x + w - 1 > SCREEN_W || r.y + 8 * r.size > SCREEN_H) return false;
    }
    return true;
}

int main() {
    Preferences::resetAll();
    Console c; c.begin();
    Adafruit_SSD1306 d(SCREEN_W, SCREEN_H, &Wire, -1);
    const float DT = GAME_DT_SECONDS;

    printf("[menu 8 băng: cuộn]\n");
    d.clearDisplay(); c.draw(d);
    CHECK(hasText(d, "ALPHA") && hasText(d, "DELTA") && !hasText(d, "ECHO") && fits(d));
    for (int i = 0; i < 7; ++i) c.update(P(BTN_DOWN), DT);
    CHECK(c.menuIndex() == 7);
    d.clearDisplay(); c.draw(d);
    CHECK(hasText(d, "MANY OPTIONS") && !hasText(d, "ALPHA") && hasText(d, "GOLF") && fits(d));
    c.update(P(BTN_DOWN), DT); CHECK(c.menuIndex() == 0);            // quay vòng
    d.clearDisplay(); c.draw(d); CHECK(hasText(d, "ALPHA"));
    c.update(P(BTN_UP), DT);   CHECK(c.menuIndex() == 7);

    printf("[options 6 cài đặt: cuộn, kẹp, lưu]\n");
    c.update(P(BTN_A), DT);
    CHECK(c.screen() == Console::Screen::Playing && many.entered == 1);
    c.update(P(BTN_START), DT); c.update(P(BTN_DOWN), DT); c.update(P(BTN_A), DT);
    CHECK(c.screen() == Console::Screen::Settings);
    d.clearDisplay(); c.draw(d);
    CHECK(hasText(d, "OPT A") && hasText(d, "OPT D") && !hasText(d, "OPT E") && fits(d));
    for (int i = 0; i < 5; ++i) c.update(P(BTN_DOWN), DT);            // tới OPT F
    d.clearDisplay(); c.draw(d);
    CHECK(hasText(d, "OPT F") && !hasText(d, "OPT A") && fits(d));
    for (int i = 0; i < 20; ++i) c.update(P(BTN_RIGHT), DT);
    CHECK(many.setting(5)->value == 9);                               // kẹp ở max
    c.update(P(BTN_B), DT);
    CHECK(Preferences::db()["esp8bit"]["manyset_5"] == 9 && Preferences::db()["esp8bit"]["manyset_0"] == 0);
    // mọi khóa NVS <= 15 ký tự
    bool keysOk = true;
    for (auto &kv : Preferences::db()["esp8bit"]) keysOk &= kv.first.size() <= 15;
    CHECK(keysOk);

    printf("\n== %d kiểm tra đạt, %d lỗi ==\n", gPass, gFail);
    return gFail == 0 ? 0 : 1;
}
