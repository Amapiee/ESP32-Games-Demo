#include "core/console.h"

#include <stdio.h>

#include "config.h"
#include "core/events.h"
#include "core/gfx8.h"
#include "core/registry.h"
#include "core/storage.h"

namespace {
constexpr uint8_t MENU_VISIBLE_ROWS     = 4;
constexpr uint8_t SETTINGS_VISIBLE_ROWS = 4;
constexpr float   QUIT_COMBO_SECONDS    = 1.0f;   // giữ START+SELECT để thoát về menu
constexpr int     ICON_FRAME_X          = 100;

const char *const kPauseItems[] = {"RESUME", "OPTIONS", "QUIT"};
constexpr uint8_t PAUSE_ITEM_COUNT = 3;

uint8_t wrapNext(uint8_t i, uint8_t n) { return static_cast<uint8_t>((i + 1) % n); }
uint8_t wrapPrev(uint8_t i, uint8_t n) { return static_cast<uint8_t>((i + n - 1) % n); }

// Chỉ số hàng đầu tiên cần vẽ để hàng đang chọn luôn nằm trong cửa sổ cuộn.
uint8_t firstVisible(uint8_t index, uint8_t count, uint8_t rows) {
    (void)count;
    return index >= rows ? static_cast<uint8_t>(index - rows + 1) : 0;
}

bool prevPressed(const InputState &in) { return in.wasPressed(BTN_UP) || in.wasPressed(BTN_LEFT); }
bool nextPressed(const InputState &in) { return in.wasPressed(BTN_DOWN) || in.wasPressed(BTN_RIGHT); }

int16_t stepOf(const Setting &s) { return s.step < 1 ? 1 : s.step; }

void nudgeSetting(Setting &s, int dir) {
    int v = s.value + dir * stepOf(s);
    if (v < s.minValue) v = s.minValue;
    if (v > s.maxValue) v = s.maxValue;
    s.value = static_cast<int16_t>(v);
}

// Nút A: tăng và quay vòng, tiện cho máy ít nút.
void cycleSetting(Setting &s) {
    int v = s.value + stepOf(s);
    if (v > s.maxValue) v = s.minValue;
    s.value = static_cast<int16_t>(v);
}

void formatSetting(const Setting &s, char *buf, size_t n) {
    if (s.labels != nullptr) {
        int idx = (s.value - s.minValue) / stepOf(s);
        const int last = (s.maxValue - s.minValue) / stepOf(s);
        if (idx < 0) idx = 0;
        if (idx > last) idx = last;
        snprintf(buf, n, "%s", s.labels[idx]);
    } else {
        snprintf(buf, n, "%d", s.value);
    }
}

void drawHeader(Adafruit_GFX &g, const char *title) {
    g.fillRect(0, 0, SCREEN_W, 10, COLOR_ON);
    g.setTextColor(COLOR_OFF);
    printCentered(g, 1, title);
    g.setTextColor(COLOR_ON);
}
}  // namespace

void Console::begin() {
    for (uint8_t i = 0; i < gameCount(); ++i) {
        Game *g = gameAt(i);
        storageLoad(*g);
        g->onSettingChanged();
    }
    const uint8_t last = storageLoadLastGame();
    menuIndex_ = last < gameCount() ? last : 0;
    screen_ = Screen::Menu;
    active_ = nullptr;
}

uint32_t Console::update(const InputState &in, float dt) {
    // Tổ hợp phím kinh điển: giữ START+SELECT một giây để về menu, ở mọi màn.
    if (screen_ != Screen::Menu) {
        if (in.isHeld(BTN_START) && in.isHeld(BTN_SELECT)) {
            comboSeconds_ += dt;
            if (comboSeconds_ >= QUIT_COMBO_SECONDS) {
                quitToMenu();
                return EVT_SELECT;
            }
        } else {
            comboSeconds_ = 0.0f;
        }
    }

    switch (screen_) {
        case Screen::Menu:     return updateMenu(in);
        case Screen::Playing:  return updatePlaying(in, dt);
        case Screen::Pause:    return updatePause(in);
        case Screen::Settings: return updateSettings(in);
    }
    return 0;
}

uint32_t Console::updateMenu(const InputState &in) {
    const uint8_t n = gameCount();
    if (n == 0) return 0;
    uint32_t ev = 0;
    if (nextPressed(in)) {
        menuIndex_ = wrapNext(menuIndex_, n);
        ev |= EVT_NAV;
    }
    if (prevPressed(in)) {
        menuIndex_ = wrapPrev(menuIndex_, n);
        ev |= EVT_NAV;
    }
    if (in.wasPressed(BTN_A) || in.wasPressed(BTN_START)) {
        launch(menuIndex_);
        ev |= EVT_SELECT;
    }
    return ev;
}

uint32_t Console::updatePlaying(const InputState &in, float dt) {
    if (in.wasPressed(BTN_START)) {
        screen_ = Screen::Pause;
        pauseIndex_ = 0;
        return EVT_SELECT;
    }
    active_->update(in, dt);
    return active_->takeEvents();
}

uint32_t Console::updatePause(const InputState &in) {
    uint32_t ev = 0;
    if (nextPressed(in)) {
        pauseIndex_ = wrapNext(pauseIndex_, PAUSE_ITEM_COUNT);
        ev |= EVT_NAV;
    }
    if (prevPressed(in)) {
        pauseIndex_ = wrapPrev(pauseIndex_, PAUSE_ITEM_COUNT);
        ev |= EVT_NAV;
    }
    if (in.wasPressed(BTN_B) || in.wasPressed(BTN_START)) {
        screen_ = Screen::Playing;
        return ev | EVT_SELECT;
    }
    if (in.wasPressed(BTN_A)) {
        ev |= EVT_SELECT;
        switch (pauseIndex_) {
            case 0: screen_ = Screen::Playing; break;
            case 1: settingIndex_ = 0; screen_ = Screen::Settings; break;
            default: quitToMenu(); break;
        }
    }
    return ev;
}

uint32_t Console::updateSettings(const InputState &in) {
    uint32_t ev = 0;
    const uint8_t n = active_->settingCount();

    // Lưu NVS khi RỜI màn Options (không lưu mỗi lần bấm) để đỡ mòn flash.
    if (in.wasPressed(BTN_B) || in.wasPressed(BTN_START)) {
        storageSave(*active_);
        screen_ = Screen::Pause;
        return EVT_SELECT;
    }
    if (n == 0) return 0;

    if (in.wasPressed(BTN_DOWN)) {
        settingIndex_ = wrapNext(settingIndex_, n);
        ev |= EVT_NAV;
    }
    if (in.wasPressed(BTN_UP)) {
        settingIndex_ = wrapPrev(settingIndex_, n);
        ev |= EVT_NAV;
    }

    Setting *s = active_->setting(settingIndex_);
    if (s != nullptr) {
        bool changed = false;
        if (in.wasPressed(BTN_RIGHT)) { nudgeSetting(*s, +1); changed = true; }
        if (in.wasPressed(BTN_LEFT))  { nudgeSetting(*s, -1); changed = true; }
        if (in.wasPressed(BTN_A))     { cycleSetting(*s);     changed = true; }
        if (changed) {
            active_->onSettingChanged();
            ev |= EVT_NAV;
        }
    }
    return ev;
}

void Console::launch(uint8_t index) {
    Game *g = gameAt(index);
    if (g == nullptr) return;
    active_ = g;
    active_->enter();
    storageSaveLastGame(index);
    comboSeconds_ = 0.0f;
    screen_ = Screen::Playing;
}

void Console::quitToMenu() {
    screen_ = Screen::Menu;
    active_ = nullptr;
    comboSeconds_ = 0.0f;
}

void Console::draw(Adafruit_GFX &g) const {
    g.setTextWrap(false);
    g.setTextSize(1);
    g.setTextColor(COLOR_ON);
    switch (screen_) {
        case Screen::Menu:
            drawMenu(g);
            break;
        case Screen::Playing:
            if (active_) active_->draw(g);
            break;
        case Screen::Pause:
            if (active_) active_->draw(g);
            drawPause(g);
            break;
        case Screen::Settings:
            drawSettings(g);
            break;
    }
}

void Console::drawMenu(Adafruit_GFX &g) const {
    drawHeader(g, "SELECT GAME");
    const uint8_t n = gameCount();
    if (n == 0) {
        printCentered(g, 28, "NO GAMES");
        return;
    }
    const uint8_t first = firstVisible(menuIndex_, n, MENU_VISIBLE_ROWS);
    for (uint8_t r = 0; r < MENU_VISIBLE_ROWS && first + r < n; ++r) {
        const uint8_t idx = static_cast<uint8_t>(first + r);
        const int y = 14 + r * 10;
        printAt(g, 2, y, idx == menuIndex_ ? ">" : " ");
        printAt(g, 12, y, gameAt(idx)->name());
    }
    // Khung "băng game": icon của game đang chọn
    g.drawRect(ICON_FRAME_X, 14, 20, 20, COLOR_ON);
    const uint8_t *icon = gameAt(menuIndex_)->icon();
    if (icon != nullptr) drawIcon16(g, ICON_FRAME_X + 2, 16, icon);
    printAt(g, 2, 56, "A:PLAY");
}

void Console::drawPause(Adafruit_GFX &g) const {
    constexpr int BW = 68, BH = 38, BX = (SCREEN_W - BW) / 2, BY = 14;
    g.fillRect(BX, BY, BW, BH, COLOR_OFF);
    g.drawRect(BX, BY, BW, BH, COLOR_ON);
    g.setTextColor(COLOR_ON);
    for (uint8_t i = 0; i < PAUSE_ITEM_COUNT; ++i) {
        const int y = BY + 5 + i * 10;
        printAt(g, BX + 6, y, i == pauseIndex_ ? ">" : " ");
        printAt(g, BX + 16, y, kPauseItems[i]);
    }
}

void Console::drawSettings(Adafruit_GFX &g) const {
    // Vẽ tiêu đề của trang Settings, sử dụng tên của mục đang hoạt động.
    drawHeader(g, active_->name());

    // Lấy tổng số lượng tùy chọn cài đặt của mục hiện tại.
    const uint8_t n = active_->settingCount();

    // Kiểm tra xem danh sách cài đặt có phần tử nào không.
    if (n == 0) {
        // Nếu không có tùy chọn, hiển thị thông báo ở giữa màn hình.
        printCentered(g, 28, "NO OPTIONS");
    } else {
        // Xác định index của phần tử đầu tiên cần hiển thị.
        // Hàm này hỗ trợ cuộn danh sách khi số tùy chọn vượt quá
        // số dòng mà màn hình có thể hiển thị.
        const uint8_t first = firstVisible(
            settingIndex_, n, SETTINGS_VISIBLE_ROWS
        );

        // Duyệt qua từng dòng có thể hiển thị trên màn hình.
        // Điều kiện first + r < n đảm bảo không truy cập vượt giới hạn
        // số lượng tùy chọn hiện có.
        for (uint8_t r = 0;
             r < SETTINGS_VISIBLE_ROWS && first + r < n; ++r) {

            // Tính index thực tế của tùy chọn trong danh sách.
            const uint8_t idx = static_cast<uint8_t>(first + r);

            // Tính tọa độ Y của dòng hiện tại.
            // Mỗi dòng cách nhau 10 pixel, bắt đầu tại Y = 14.
            const int y = 14 + r * 10;

            // Lấy con trỏ đến đối tượng Setting tại index tương ứng.
            const Setting *s = active_->setting(idx);

            // Kiểm tra con trỏ có hợp lệ không.
            // Nếu nullptr, bỏ qua phần tử này và chuyển sang vòng lặp tiếp theo.
            if (s == nullptr) continue;

            // Hiển thị dấu ">" nếu đây là tùy chọn đang được chọn.
            // Nếu không, hiển thị một khoảng trắng.
            printAt(g, 2, y, idx == settingIndex_ ? ">" : " ");

            // Hiển thị tên của tùy chọn tại vị trí X = 12.
            printAt(g, 12, y, s->name);

            // Tạo bộ đệm ký tự 16 byte để lưu giá trị Setting sau khi định dạng.
            char buf[16];

            // Chuyển giá trị Setting thành chuỗi ký tự và lưu vào buf.
            // sizeof buf cung cấp kích thước bộ đệm để hạn chế ghi tràn.
            formatSetting(*s, buf, sizeof buf);

            // Hiển thị giá trị Setting ở phía bên phải màn hình.
            // SCREEN_W - 2 là vị trí X gần mép phải màn hình.
            printRight(g, SCREEN_W - 2, y, buf);
        }
    }
}
// Ve giao dien settings cua game len man hinh OLED su dung thu vien Adafruit_GFX.
/*
Hiển thị tiêu đề của trang cài đặt.
Kiểm tra xem trang hiện tại có tùy chọn nào không.
Nếu có, hiển thị danh sách các tùy chọn.
Đánh dấu tùy chọn đang được chọn bằng ký tự >.
Hiển thị giá trị hiện tại của từng tùy chọn ở phía bên phải.
Hiển thị hướng dẫn điều khiển ở cuối màn hình.
*/
