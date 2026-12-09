// Test logic trên PC: Console, Pong, lưu cài đặt, chống dội. Dùng registry thật (Pong + 2 băng giữ chỗ).
#include <math.h>
#include <stdio.h>
#include <string>

#include "Preferences.h"
#include "config.h"
#include "core/console.h"
#include "core/debounce.h"
#include "core/events.h"
#include "core/gfx8.h"
#include "core/registry.h"
#include "core/storage.h"
#include "games/pong.h"
#include "Adafruit_SSD1306.h"

static int gFail = 0, gPass = 0;
#define CHECK(cond) do { if (cond) ++gPass; else { ++gFail; printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)

static const float DT = GAME_DT_SECONDS;
static InputState P(Button b) { InputState s; s.pressed = btnMask(b); s.held = btnMask(b); return s; }
static InputState H(uint16_t mask) { InputState s; s.held = mask; return s; }
static InputState NONE() { return InputState(); }
static PongGame *pong() { return static_cast<PongGame *>(gameAt(0)); }

static void resetWorld() {
    Preferences::resetAll();
    Setting *s;
    s = pong()->setting(0); s->value = 0;
    s = pong()->setting(1); s->value = 1;
    s = pong()->setting(2); s->value = 1;
    s = pong()->setting(3); s->value = 7;
}

// ---- kiểm tra chữ không tràn màn hình ----
static bool textFits(const Adafruit_SSD1306 &d, std::string *why = nullptr) {
    for (const auto &r : d.runs()) {
        const int w = static_cast<int>(r.text.size()) * 6 * r.size;
        if (r.x < 0 || r.y < 0 || r.x + w - 1 > SCREEN_W || r.y + 8 * r.size > SCREEN_H) {
            if (why) *why = "'" + r.text + "' tại (" + std::to_string(r.x) + "," + std::to_string(r.y) + ") rộng " + std::to_string(w);
            return false;
        }
    }
    return true;
}
static bool hasText(const Adafruit_SSD1306 &d, const char *t) {
    for (const auto &r : d.runs()) if (r.text == t) return true;
    return false;
}
static void dump(const Adafruit_SSD1306 &d, const char *title) {
    printf("\n--- %s ---\n", title);
    for (int y = 0; y < SCREEN_H; y += 2) {
        std::string line;
        for (int x = 0; x < SCREEN_W; x += 2) {
            uint8_t a = d.pixel(x, y), b = d.pixel(x + 1, y), c = d.pixel(x, y + 1), e = d.pixel(x + 1, y + 1);
            uint8_t m = a | b | c | e;
            bool text = (a == 2) || (b == 2) || (c == 2) || (e == 2);
            line += m == 0 ? ' ' : (text ? 'T' : '#');
        }
        while (!line.empty() && line.back() == ' ') line.pop_back();
        printf("|%s\n", line.c_str());
    }
}

static void testDebounce() {
    printf("[debounce]\n");
    Debounce d;
    int presses = 0, releases = 0;
    // nhiễu khi nhấn: 1 0 1 1 0 1 1 1 1 1 -> chỉ 1 lần nhấn
    const int bounce[] = {1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1};
    for (int v : bounce) { int e = d.update(v, 4); presses += e > 0; releases += e < 0; }
    CHECK(presses == 1 && releases == 0 && d.stable);
    // nhả có nhiễu
    const int rel[] = {0, 1, 0, 0, 0, 0, 0, 0};
    for (int v : rel) { int e = d.update(v, 4); presses += e > 0; releases += e < 0; }
    CHECK(presses == 1 && releases == 1 && !d.stable);
    // xung ngắn hơn ngưỡng bị loại
    Debounce g; int edges = 0;
    const int glitch[] = {0, 1, 1, 0, 0, 1, 0, 0, 0};
    for (int v : glitch) edges += g.update(v, 4) != 0;
    CHECK(edges == 0);
}

static void testConsoleFlow() {
    printf("[console: điều hướng menu -> chơi -> tạm dừng -> options -> thoát]\n");
    resetWorld();
    Console c; c.begin();
    CHECK(c.screen() == Console::Screen::Menu && c.menuIndex() == 0);
    CHECK(gameCount() == 3);

    uint32_t ev = c.update(P(BTN_DOWN), DT);
    CHECK(c.menuIndex() == 1 && (ev & EVT_NAV));
    c.update(P(BTN_UP), DT);   CHECK(c.menuIndex() == 0);
    c.update(P(BTN_UP), DT);   CHECK(c.menuIndex() == 2);   // quay vòng
    c.update(P(BTN_RIGHT), DT); CHECK(c.menuIndex() == 0);
    c.update(NONE(), DT);      CHECK(c.menuIndex() == 0);   // không bấm thì đứng yên

    ev = c.update(P(BTN_A), DT);
    CHECK(c.screen() == Console::Screen::Playing && c.activeGame() == gameAt(0) && (ev & EVT_SELECT));

    float bx0, by0, py, ay, bx1, by1;
    pong()->debugState(bx0, by0, py, ay);
    for (int i = 0; i < 30; ++i) c.update(NONE(), DT);
    pong()->debugState(bx1, by1, py, ay);
    CHECK(bx1 != bx0 || by1 != by0);                         // game thật sự chạy

    c.update(P(BTN_START), DT);
    CHECK(c.screen() == Console::Screen::Pause);
    pong()->debugState(bx0, by0, py, ay);
    for (int i = 0; i < 30; ++i) c.update(NONE(), DT);
    pong()->debugState(bx1, by1, py, ay);
    CHECK(bx1 == bx0 && by1 == by0);                         // tạm dừng thì game đứng

    c.update(P(BTN_B), DT);    CHECK(c.screen() == Console::Screen::Playing);
    c.update(P(BTN_START), DT);
    c.update(P(BTN_DOWN), DT); // OPTIONS
    c.update(P(BTN_A), DT);    CHECK(c.screen() == Console::Screen::Settings);

    Setting *ai = pong()->setting(1);
    c.update(P(BTN_DOWN), DT);                               // chọn AI LEVEL
    c.update(P(BTN_RIGHT), DT); CHECK(ai->value == 2);
    c.update(P(BTN_RIGHT), DT); CHECK(ai->value == 2);       // kẹp ở max
    c.update(P(BTN_LEFT), DT);  CHECK(ai->value == 1);
    c.update(P(BTN_LEFT), DT);  c.update(P(BTN_LEFT), DT); CHECK(ai->value == 0);  // kẹp ở min
    c.update(P(BTN_A), DT);     CHECK(ai->value == 1);       // A tăng
    c.update(P(BTN_A), DT);     CHECK(ai->value == 2);
    c.update(P(BTN_A), DT);     CHECK(ai->value == 0);       // A quay vòng
    c.update(P(BTN_RIGHT), DT); c.update(P(BTN_RIGHT), DT); CHECK(ai->value == 2);
    // Chưa rời màn Options thì chưa lưu
    CHECK(Preferences::db()["esp8bit"].count("pong_1") == 0);
    Setting *win = pong()->setting(3);
    c.update(P(BTN_DOWN), DT); c.update(P(BTN_DOWN), DT);    // WIN SCORE
    c.update(P(BTN_RIGHT), DT); CHECK(win->value == 9);      // step = 2
    c.update(P(BTN_UP), DT);   c.update(P(BTN_UP), DT); c.update(P(BTN_UP), DT); // lên CONTROL
    c.update(P(BTN_UP), DT);                                  // quay vòng lên WIN SCORE
    c.update(P(BTN_LEFT), DT); CHECK(win->value == 7);
    c.update(P(BTN_B), DT);
    CHECK(c.screen() == Console::Screen::Pause);
    CHECK(Preferences::db()["esp8bit"]["pong_1"] == 2 && Preferences::db()["esp8bit"]["pong_3"] == 7);

    // quay lại Pause: con trỏ vẫn ở OPTIONS (mục 1), XUỐNG một lần tới QUIT
    c.update(P(BTN_DOWN), DT);
    c.update(P(BTN_A), DT);
    CHECK(c.screen() == Console::Screen::Menu && c.activeGame() == nullptr);
}

static void testPersistence() {
    printf("[lưu/nạp cài đặt và game chơi gần nhất]\n");
    resetWorld();
    pong()->setting(1)->value = 2; pong()->setting(3)->value = 13;
    storageSave(*pong());
    pong()->setting(1)->value = 1; pong()->setting(3)->value = 7;   // giả lập khởi động lại
    Console c; c.begin();
    CHECK(pong()->setting(1)->value == 2 && pong()->setting(3)->value == 13);

    c.update(P(BTN_DOWN), DT);
    c.update(P(BTN_A), DT);                                   // chơi băng số 1 (giữ chỗ)
    Console c2; c2.begin();
    CHECK(c2.menuIndex() == 1);                               // nhớ băng cuối cùng

    // dữ liệu NVS hỏng/lệch phải bị kẹp về khoảng hợp lệ
    Preferences::db()["esp8bit"]["pong_3"] = 99;
    Preferences::db()["esp8bit"]["pong_0"] = -5;
    Preferences::db()["esp8bit"]["last"] = 200;
    Console c3; c3.begin();
    CHECK(pong()->setting(3)->value == 15 && pong()->setting(0)->value == 0);
    CHECK(c3.menuIndex() == 0);                               // chỉ số game không tồn tại -> 0

    // lần chạy đầu: chưa có namespace -> giữ mặc định, không lỗi
    resetWorld();
    Console c4; c4.begin();
    CHECK(pong()->setting(3)->value == 7 && c4.menuIndex() == 0);
}

static void testCombo() {
    printf("[tổ hợp START+SELECT giữ 1 giây]\n");
    resetWorld();
    Console c; c.begin(); c.update(P(BTN_A), DT);
    CHECK(c.screen() == Console::Screen::Playing);
    const uint16_t both = btnMask(BTN_START) | btnMask(BTN_SELECT);
    for (int i = 0; i < 30; ++i) c.update(H(both), DT);      // 0,5 s rồi nhả
    c.update(NONE(), DT);
    CHECK(c.screen() == Console::Screen::Playing);
    for (int i = 0; i < 30; ++i) c.update(H(both), DT);      // bộ đếm phải đã về 0, nên tới đây vẫn chưa đủ
    CHECK(c.screen() == Console::Screen::Playing);
    for (int i = 0; i < 40; ++i) c.update(H(both), DT);      // đủ > 1 s liên tục
    CHECK(c.screen() == Console::Screen::Menu);

    // từ màn Options cũng thoát được
    c.update(P(BTN_A), DT); c.update(P(BTN_START), DT); c.update(P(BTN_DOWN), DT); c.update(P(BTN_A), DT);
    CHECK(c.screen() == Console::Screen::Settings);
    for (int i = 0; i < 70; ++i) c.update(H(both), DT);
    CHECK(c.screen() == Console::Screen::Menu);
}

static void testStubOptions() {
    printf("[băng không có cài đặt]\n");
    resetWorld();
    Console c; c.begin();
    c.update(P(BTN_DOWN), DT); c.update(P(BTN_A), DT);       // SNAKE giữ chỗ
    CHECK(c.screen() == Console::Screen::Playing);
    for (int i = 0; i < 10; ++i) c.update(NONE(), DT);
    c.update(P(BTN_START), DT); c.update(P(BTN_DOWN), DT); c.update(P(BTN_A), DT);
    CHECK(c.screen() == Console::Screen::Settings);
    Adafruit_SSD1306 d(SCREEN_W, SCREEN_H, &Wire, -1);
    d.clearDisplay(); c.draw(d);
    CHECK(hasText(d, "NO OPTIONS") && textFits(d));
    c.update(P(BTN_LEFT), DT); c.update(P(BTN_A), DT); c.update(P(BTN_DOWN), DT);   // không được sập
    CHECK(c.screen() == Console::Screen::Settings);
    c.update(P(BTN_B), DT);
    CHECK(c.screen() == Console::Screen::Pause);
}

static void testPong() {
    printf("[pong: bất biến vật lý, điểm, thắng, chơi lại]\n");
    resetWorld();
    srand(12345);
    PongGame *g = pong();
    g->setting(3)->value = 5;
    g->setting(1)->value = 2;                                 // AI khó
    g->enter();
    int scoreEvents = 0, winEvents = 0, hitEvents = 0, ticks = 0;
    bool finite = true, bounds = true;
    InputState in;
    while (!g->isGameOver() && ticks < 60 * 3600) {
        in.joyY = static_cast<uint16_t>(rand() % 4096);       // người chơi quơ ngẫu nhiên
        g->update(in, DT);
        uint32_t e = g->takeEvents();
        scoreEvents += (e & EVT_SCORE) != 0; winEvents += (e & EVT_WIN) != 0; hitEvents += (e & EVT_HIT) != 0;
        float bx, by, py, ay; g->debugState(bx, by, py, ay);
        finite &= isfinite(bx) && isfinite(by) && isfinite(py) && isfinite(ay);
        bounds &= by >= 0 && by <= SCREEN_H && py >= 7 - 0.01f && py <= 57 + 0.01f && ay >= 7 - 0.01f && ay <= 57 + 0.01f
               && bx > -10 && bx < SCREEN_W + 10;
        ++ticks;
    }
    printf("  (ván kết thúc sau %d tick = %.1f s, tỉ số %d:%d, %d lần chạm)\n", ticks, ticks * DT, g->playerScore(), g->aiScore(), hitEvents);
    CHECK(finite && bounds);
    CHECK(g->isGameOver() && winEvents == 1);
    CHECK(g->playerScore() == 5 || g->aiScore() == 5);
    CHECK(scoreEvents == g->playerScore() + g->aiScore());
    // sau GameOver mọi thứ đứng yên, không phát thêm sự kiện
    for (int i = 0; i < 100; ++i) g->update(in, DT);
    CHECK(g->takeEvents() == 0);
    g->update(P(BTN_A), DT);                                  // A: chơi lại
    CHECK(!g->isGameOver() && g->playerScore() == 0 && g->aiScore() == 0);
    CHECK(g->setting(3)->value == 5);                         // cài đặt được giữ

    // điều khiển bằng nút
    g->setting(0)->value = 1; g->enter();
    float bx, by, py, ay;
    for (int i = 0; i < 180; ++i) g->update(H(btnMask(BTN_DOWN)), DT);
    g->debugState(bx, by, py, ay); CHECK(fabsf(py - 57.0f) < 0.01f || g->isGameOver());
    g->enter();
    for (int i = 0; i < 180; ++i) g->update(H(btnMask(BTN_UP)), DT);
    g->debugState(bx, by, py, ay); CHECK(fabsf(py - 7.0f) < 0.01f || g->isGameOver());
    // điều khiển bằng joystick: vợt bám theo trong khoảng 1 s
    g->setting(0)->value = 0; g->enter();
    in = InputState(); in.joyY = 4095;
    for (int i = 0; i < 60; ++i) g->update(in, DT);
    g->debugState(bx, by, py, ay); CHECK(py > 55.0f || g->isGameOver());
    in.joyY = 0; g->enter();
    for (int i = 0; i < 60; ++i) g->update(in, DT);
    g->debugState(bx, by, py, ay); CHECK(py < 9.0f || g->isGameOver());
}

static void testPongHits() {
    printf("[pong: va chạm vợt khi người chơi bám theo bóng]\n");
    resetWorld();
    srand(99);
    PongGame *g = pong();
    g->setting(1)->value = 0;      // AI dễ
    g->setting(3)->value = 15;
    g->enter();
    int hits = 0, ticks = 0;
    float minBallX = 1e9f;
    InputState in;
    while (!g->isGameOver() && ticks < 60 * 120) {
        float bx, by, py, ay; g->debugState(bx, by, py, ay);
        in.joyY = static_cast<uint16_t>(fminf(4095.0f, fmaxf(0.0f, (by - 7.0f) / 50.0f * 4095.0f)));
        g->update(in, DT);
        hits += (g->takeEvents() & EVT_HIT) != 0;
        g->debugState(bx, by, py, ay);
        if (bx < minBallX) minBallX = bx;
        ++ticks;
    }
    printf("  (%d lần chạm trong %.1f s, tỉ số %d:%d)\n", hits, ticks * DT, g->playerScore(), g->aiScore());
    // Bản gốc không đổi góc/tốc độ khi chạm vợt nên rally có thể kéo dài vô hạn: không đòi hỏi ai ghi điểm.
    CHECK(hits >= 5);
    CHECK(minBallX >= 8.99f);        // bóng bị đẩy ra trước mặt vợt, không bao giờ lọt ra sau
}

static void testDrawing() {
    printf("[vẽ: chữ nằm trong màn hình ở mọi màn]\n");
    resetWorld();
    Adafruit_SSD1306 d(SCREEN_W, SCREEN_H, &Wire, -1);
    std::string why;
    Console c; c.begin();

    d.clearDisplay(); c.draw(d);
    CHECK(textFits(d, &why) && hasText(d, "PONG") && hasText(d, "SNAKE") && hasText(d, "SELECT GAME"));
    if (!why.empty()) printf("  lỗi: %s\n", why.c_str());
    dump(d, "MENU (chọn PONG; khung phải là icon băng game)");

    c.update(P(BTN_A), DT); for (int i = 0; i < 90; ++i) c.update(NONE(), DT);
    d.clearDisplay(); c.draw(d);
    CHECK(textFits(d, &why)); if (!why.empty()) printf("  lỗi: %s\n", why.c_str());
    dump(d, "PONG đang chơi");

    c.update(P(BTN_START), DT);
    d.clearDisplay(); c.draw(d);
    CHECK(textFits(d, &why) && hasText(d, "RESUME") && hasText(d, "OPTIONS") && hasText(d, "QUIT"));
    dump(d, "PAUSE (phủ lên khung game)");

    c.update(P(BTN_DOWN), DT); c.update(P(BTN_A), DT);
    d.clearDisplay(); c.draw(d);
    CHECK(textFits(d, &why) && hasText(d, "CONTROL") && hasText(d, "STICK") && hasText(d, "NORMAL") && hasText(d, "7"));
    if (!why.empty()) printf("  lỗi: %s\n", why.c_str());
    dump(d, "OPTIONS của PONG");

    // GameOver
    PongGame *g = pong(); g->setting(3)->value = 3; g->setting(1)->value = 2; g->enter();
    srand(7); InputState in; int t = 0;
    while (!g->isGameOver() && t++ < 60 * 3600) { in.joyY = rand() % 4096; g->update(in, DT); }
    d.clearDisplay(); g->draw(d);
    CHECK(textFits(d, &why) && (hasText(d, "YOU WIN!") || hasText(d, "AI WINS")) && hasText(d, "A:AGAIN"));
    dump(d, "PONG: kết thúc ván");

    // icon ở độ phân giải thật
    printf("\n--- icon PONG 16x16 và dấu hỏi ---\n");
    for (const uint8_t *icon : {pong()->icon(), gameAt(1)->icon()}) {
        for (int y = 0; y < 16; ++y) {
            for (int x = 0; x < 16; ++x) putchar((icon[y * 2 + x / 8] & (128 >> (x & 7))) ? '#' : '.');
            putchar('\n');
        }
        putchar('\n');
    }
}

int main() {
    testDebounce();
    testConsoleFlow();
    testPersistence();
    testCombo();
    testStubOptions();
    testPong();
    testPongHits();
    testDrawing();
    printf("\n== %d kiểm tra đạt, %d lỗi ==\n", gPass, gFail);
    return gFail == 0 ? 0 : 1;
}
