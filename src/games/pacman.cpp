#include "games/pacman.h"

#include <esp_system.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "config.h"
#include "core/events.h"
#include "core/gfx8.h"

// ============================================================
//  Bản đồ 21 × 14 ô (đối xứng trái-phải và trên-dưới)
//  T_WALL=0  T_DOT=1  T_PELLET=2  T_EMPTY=3  T_GHOST=4
// ============================================================
//clang-format off
const uint8_t PacmanGame::INIT_MAP[MAP_H][MAP_W] = {
//   0  1  2  3  4  5  6  7  8  9 10 11 12 13 14 15 16 17 18 19 20
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, // 0
    {0, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 0}, // 1
    {0, 2, 0, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1, 1, 0, 0, 2, 0}, // 2
    {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0}, // 3
    {0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 1, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0}, // 4
    {0, 1, 1, 1, 1, 1, 1, 3, 3, 3, 3, 3, 3, 3, 1, 1, 1, 1, 1, 1, 0}, // 5
    {0, 0, 0, 0, 1, 0, 1, 3, 0, 0, 3, 0, 0, 3, 1, 0, 1, 0, 0, 0, 0}, // 6
    {0, 1, 1, 1, 1, 0, 1, 3, 4, 4, 4, 4, 4, 3, 1, 0, 1, 1, 1, 1, 0}, // 7
    {0, 0, 0, 0, 1, 0, 1, 3, 0, 0, 3, 0, 0, 3, 1, 0, 1, 0, 0, 0, 0}, // 8
    {0, 1, 1, 1, 1, 1, 1, 3, 3, 3, 3, 3, 3, 3, 1, 1, 1, 1, 1, 1, 0}, // 9
    {0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 1, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0}, // 10
    {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0}, // 11
    {0, 2, 0, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1, 1, 0, 0, 2, 0}, // 12
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, // 13
};
//clang-format on

namespace {
// Icon 16×16: hình tròn Pac-Man đang ăn
static const uint8_t ICON_PACMAN[32] PROGMEM = {
    0x07,0xE0, 0x1F,0xF8, 0x3F,0xFC, 0x7F,0xFE,
    0x7F,0x80, 0xFF,0x00, 0xFE,0x00, 0xFC,0x00,
    0xFE,0x00, 0xFF,0x00, 0x7F,0x80, 0x7F,0xFE,
    0x3F,0xFC, 0x1F,0xF8, 0x07,0xE0, 0x00,0x00,
};

// Tốc độ di chuyển (giây/ô)
static constexpr float PAC_INTERVAL       = 0.14f;
static constexpr float GHOST_INTERVAL     = 0.20f;
static constexpr float GHOST_FRIGHT_INTERVAL = 0.35f;
static constexpr float GHOST_EATEN_INTERVAL  = 0.10f;
static constexpr float PELLET_DURATION    = 6.0f;
static constexpr float DEATH_PAUSE        = 1.5f;

inline int iabs(int v) { return v < 0 ? -v : v; }
} // namespace

// ============================================================

PacmanGame::PacmanGame() = default;

const uint8_t *PacmanGame::icon() const { return ICON_PACMAN; }

// ---- Khởi tạo / reset ----------------------------------------

uint16_t PacmanGame::countDots() const {
    uint16_t n = 0;
    for (int y = 0; y < MAP_H; y++)
        for (int x = 0; x < MAP_W; x++)
            if (map_[y][x] == T_DOT || map_[y][x] == T_PELLET) n++;
    return n;
}

void PacmanGame::resetPositions() {
    // Pac-Man xuất phát giữa hàng 11, hướng phải
    pac_ = { 10, 11, 1, 0, 1, 0, 0.0f };

    // Hồn ma trong nhà (ô T_GHOST tại hàng 7, cột 8-12)
    // Ghost 0 (Blinky): thả ngay, Ghost 1: 3s, Ghost 2: 7s
    static const int8_t GX[NUM_GHOSTS] = { 10, 9, 11 };
    for (int i = 0; i < NUM_GHOSTS; i++) {
        ghosts_[i] = {
            GX[i], 7,                    // vị trí trong nhà
            0, -1,                        // hướng lên
            false, false, false,          // frightened, eaten, active
            0.0f,                         // moveTimer
            static_cast<float>(i * 4)    // releaseIn: 0s, 4s, 8s
        };
    }

    pelletTimer_ = 0.0f;
    ghostsEaten_ = 0;
    deathTimer_  = 0.0f;
}

void PacmanGame::enter() {
    memcpy(map_, INIT_MAP, sizeof map_);
    score_    = 0;
    lives_    = 3;
    phase_    = Phase::Playing;
    dotsLeft_ = countDots();
    resetPositions();
}

// ---- Điều kiện đi được ----------------------------------------

bool PacmanGame::canWalkPac(int x, int y) const {
    if (x < 0 || x >= MAP_W || y < 0 || y >= MAP_H) return false;
    const uint8_t t = map_[y][x];
    return t != T_WALL && t != T_GHOST;
}

bool PacmanGame::canWalkGhost(int x, int y) const {
    if (x < 0 || x >= MAP_W || y < 0 || y >= MAP_H) return false;
    return map_[y][x] != T_WALL;  // hồn ma đi được cả T_GHOST và T_EMPTY
}

// ---- Di chuyển Pac-Man ----------------------------------------

void PacmanGame::movePac(float dt) {
    pac_.moveTimer += dt;
    if (pac_.moveTimer < PAC_INTERVAL) return;
    pac_.moveTimer -= PAC_INTERVAL;

    // Thử hướng mong muốn trước
    if (canWalkPac(pac_.x + pac_.wdx, pac_.y + pac_.wdy)) {
        pac_.dx = pac_.wdx;
        pac_.dy = pac_.wdy;
    }
    // Di chuyển theo hướng hiện tại nếu có thể
    if (pac_.dx != 0 || pac_.dy != 0) {
        const int nx = pac_.x + pac_.dx;
        const int ny = pac_.y + pac_.dy;
        if (canWalkPac(nx, ny)) {
            pac_.x = static_cast<int8_t>(nx);
            pac_.y = static_cast<int8_t>(ny);
        }
    }

    // Ăn chấm / viên năng lượng
    uint8_t &tile = map_[pac_.y][pac_.x];
    if (tile == T_DOT) {
        tile = T_EMPTY;
        score_ += 10;
        dotsLeft_--;
        emit(EVT_HIT);
        if (dotsLeft_ == 0) { phase_ = Phase::Win; emit(EVT_WIN); }
    } else if (tile == T_PELLET) {
        tile = T_EMPTY;
        score_ += 50;
        dotsLeft_--;
        emit(EVT_SCORE);
        pelletTimer_ = PELLET_DURATION;
        ghostsEaten_ = 0;
        for (int i = 0; i < NUM_GHOSTS; i++) {
            if (!ghosts_[i].eaten) ghosts_[i].frightened = true;
        }
        if (dotsLeft_ == 0) { phase_ = Phase::Win; emit(EVT_WIN); }
    }
}

// ---- Di chuyển một hồn ma -------------------------------------

void PacmanGame::moveGhostToward(Ghost &g, int tx, int ty) {
    // Hướng ưu tiên: thử 4 hướng, chọn gần đích nhất, không đảo ngược
    static const int8_t DX[4] = { 0,  0, -1,  1 };
    static const int8_t DY[4] = {-1,  1,  0,  0 };
    int8_t  bestDX = g.dx, bestDY = g.dy;
    int     bestDist = 100000;
    bool    foundMove = false;
    const bool moving = (g.dx != 0 || g.dy != 0);

    for (int i = 0; i < 4; i++) {
        // Không cho phép đảo chiều 180°
        if (moving && DX[i] == -g.dx && DY[i] == -g.dy) continue;
        const int nx = g.x + DX[i];
        const int ny = g.y + DY[i];
        if (!canWalkGhost(nx, ny)) continue;
        const int dist = iabs(nx - tx) + iabs(ny - ty);
        if (dist < bestDist) {
            bestDist = dist;
            bestDX = DX[i];
            bestDY = DY[i];
            foundMove = true;
        }
    }
    if (!foundMove) {
        // Chỉ còn cách đảo ngược
        bestDX = static_cast<int8_t>(-g.dx);
        bestDY = static_cast<int8_t>(-g.dy);
        // Nếu vẫn không đi được, đứng yên
        if (!canWalkGhost(g.x + bestDX, g.y + bestDY)) return;
    }
    g.dx = bestDX;
    g.dy = bestDY;
    g.x  = static_cast<int8_t>(g.x + g.dx);
    g.y  = static_cast<int8_t>(g.y + g.dy);
}

void PacmanGame::moveOneGhost(Ghost &g) {
    if (g.eaten) {
        // Quay về nhà (ô T_GHOST tại 10,7)
        moveGhostToward(g, 10, 7);
        if (map_[g.y][g.x] == T_GHOST) {
            // Đã về đến nhà
            g.eaten     = false;
            g.active    = false;
            g.frightened= false;
            g.releaseIn = 4.0f;
            g.dx = 0; g.dy = -1;
        }
        return;
    }

    if (!g.active) {
        // Chưa được thả: đứng yên trong nhà
        return;
    }

    if (g.frightened) {
        // Sợ hãi: di chuyển ngẫu nhiên
        static const int8_t DX[4] = { 0, 0, -1, 1 };
        static const int8_t DY[4] = {-1, 1,  0, 0 };
        // Xáo trộn 4 hướng bằng Fisher-Yates nhỏ
        uint8_t order[4] = {0,1,2,3};
        for (int i = 3; i > 0; i--) {
            const int j = esp_random() % (i + 1);
            const uint8_t tmp = order[i]; order[i] = order[j]; order[j] = tmp;
        }
        const bool moving = (g.dx != 0 || g.dy != 0);
        for (int k = 0; k < 4; k++) {
            const int i = order[k];
            if (moving && DX[i] == -g.dx && DY[i] == -g.dy) continue;
            if (canWalkGhost(g.x + DX[i], g.y + DY[i])) {
                g.dx = DX[i]; g.dy = DY[i];
                g.x  = static_cast<int8_t>(g.x + g.dx);
                g.y  = static_cast<int8_t>(g.y + g.dy);
                return;
            }
        }
        // Không còn hướng nào → đảo chiều
        if (canWalkGhost(g.x - g.dx, g.y - g.dy)) {
            g.x = static_cast<int8_t>(g.x - g.dx);
            g.y = static_cast<int8_t>(g.y - g.dy);
        }
        return;
    }

    // Đang đuổi: chưa thoát khỏi nhà → đích là lối ra (10,4)
    if (g.y >= 5 && map_[g.y][g.x] != T_WALL) {
        // Vẫn ở vùng nhà/hành lang → target lối thoát
        moveGhostToward(g, 10, 4);
        // Kiểm tra đã vào bản đồ chính (hàng <= 4 và ô là D/E)
        if (g.y <= 4) g.active = true;
    } else {
        // Trên bản đồ chính: đuổi theo Pac-Man
        moveGhostToward(g, pac_.x, pac_.y);
    }
}

void PacmanGame::moveGhosts(float dt) {
    for (int i = 0; i < NUM_GHOSTS; i++) {
        Ghost &g = ghosts_[i];

        // Đếm ngược thả ra
        if (!g.active && !g.eaten) {
            g.releaseIn -= dt;
            if (g.releaseIn <= 0.0f) {
                g.active    = true;
                g.releaseIn = 0.0f;
            }
        }

        // Tick tốc độ
        float interval = GHOST_INTERVAL;
        if (g.eaten)        interval = GHOST_EATEN_INTERVAL;
        else if (g.frightened) interval = GHOST_FRIGHT_INTERVAL;

        g.moveTimer += dt;
        if (g.moveTimer >= interval) {
            g.moveTimer -= interval;
            moveOneGhost(g);
        }
    }
}

// ---- Kiểm tra va chạm hồn ma / Pac-Man -----------------------

void PacmanGame::checkCollisions() {
    for (int i = 0; i < NUM_GHOSTS; i++) {
        Ghost &g = ghosts_[i];
        if (g.x != pac_.x || g.y != pac_.y) continue;

        if (g.frightened && !g.eaten) {
            // Pac-Man ăn hồn ma
            g.frightened = false;
            g.eaten      = true;
            ghostsEaten_++;
            const int32_t pts = 200 * (1 << (ghostsEaten_ - 1 > 3 ? 3 : ghostsEaten_ - 1));
            score_ += pts;
            emit(EVT_SCORE);
        } else if (!g.frightened && !g.eaten) {
            // Hồn ma bắt được Pac-Man
            phase_      = Phase::Dying;
            deathTimer_ = DEATH_PAUSE;
            emit(EVT_WIN);
            return;
        }
    }
}

// ---- Update chính ---------------------------------------------

void PacmanGame::update(const InputState &in, float dt) {
    if (phase_ == Phase::GameOver || phase_ == Phase::Win) {
        if (in.wasPressed(BTN_A) || in.wasPressed(BTN_START)) enter();
        return;
    }

    if (phase_ == Phase::Dying) {
        deathTimer_ -= dt;
        if (deathTimer_ <= 0.0f) {
            lives_--;
            if (lives_ == 0) {
                phase_ = Phase::GameOver;
            } else {
                phase_ = Phase::Playing;
                // Giữ bản đồ (chấm đã ăn vẫn mất), chỉ reset vị trí
                for (int i = 0; i < NUM_GHOSTS; i++) ghosts_[i].frightened = false;
                pelletTimer_ = 0.0f;
                ghostsEaten_ = 0;
                static const int8_t GX[NUM_GHOSTS] = { 10, 9, 11 };
                for (int i = 0; i < NUM_GHOSTS; i++) {
                    ghosts_[i] = {GX[i], 7, 0, -1, false, false, false,
                                  0.0f, static_cast<float>(i * 4)};
                }
                pac_ = { 10, 11, 1, 0, 1, 0, 0.0f };
            }
        }
        return;
    }

    // Input: cập nhật hướng mong muốn
    if (in.wasPressed(BTN_LEFT)  || in.isHeld(BTN_LEFT))  { pac_.wdx = -1; pac_.wdy = 0; }
    if (in.wasPressed(BTN_RIGHT) || in.isHeld(BTN_RIGHT)) { pac_.wdx =  1; pac_.wdy = 0; }
    if (in.wasPressed(BTN_UP)    || in.isHeld(BTN_UP))    { pac_.wdx =  0; pac_.wdy = -1; }
    if (in.wasPressed(BTN_DOWN)  || in.isHeld(BTN_DOWN))  { pac_.wdx =  0; pac_.wdy =  1; }

    // Joystick
    if (JOY_AS_DPAD) {
        if (in.joyX < JOY_DPAD_LOW)  { pac_.wdx = -1; pac_.wdy = 0; }
        if (in.joyX > JOY_DPAD_HIGH) { pac_.wdx =  1; pac_.wdy = 0; }
        if (in.joyY < JOY_DPAD_LOW)  { pac_.wdx =  0; pac_.wdy = -1; }
        if (in.joyY > JOY_DPAD_HIGH) { pac_.wdx =  0; pac_.wdy =  1; }
    }

    // Giảm thời gian sợ hãi
    if (pelletTimer_ > 0.0f) {
        pelletTimer_ -= dt;
        if (pelletTimer_ <= 0.0f) {
            pelletTimer_ = 0.0f;
            for (int i = 0; i < NUM_GHOSTS; i++) ghosts_[i].frightened = false;
        }
    }

    movePac(dt);
    if (phase_ != Phase::Playing) return;  // có thể Win sau ăn chấm cuối
    moveGhosts(dt);
    checkCollisions();
}

// ---- Vẽ -------------------------------------------------------

void PacmanGame::drawGhost(Adafruit_GFX &g, const Ghost &gh) const {
    const int px = MAP_DX + gh.x * TILE;
    const int py = MAP_DY + gh.y * TILE;
    if (gh.eaten) {
        // Chỉ vẽ 2 mắt
        g.drawPixel(px + 1, py + 1, COLOR_ON);
        g.drawPixel(px + 3, py + 1, COLOR_ON);
        return;
    }
    if (gh.frightened) {
        // Sợ hãi: hình vuông rỗng
        g.drawRect(px + 1, py + 1, 3, 3, COLOR_ON);
        return;
    }
    // Hồn ma bình thường: thân 4×3 + 2 sừng + 2 mắt
    g.fillRect(px,     py + 1, 4, 3, COLOR_ON);  // thân chính
    g.drawPixel(px,     py,     COLOR_ON);         // sừng trái
    g.drawPixel(px + 3, py,     COLOR_ON);         // sừng phải
    // Mắt: xóa 2 pixel (màu tắt) trên nền thân
    g.drawPixel(px + 1, py + 1, COLOR_OFF);
    g.drawPixel(px + 3, py + 1, COLOR_OFF);
}

void PacmanGame::drawPac(Adafruit_GFX &g) const {
    const int cx = MAP_DX + pac_.x * TILE + 2;
    const int cy = MAP_DY + pac_.y * TILE + 2;
    g.fillCircle(cx, cy, 2, COLOR_ON);

    // Vẽ "mồm" bằng cách xóa một góc theo hướng di chuyển
    if (pac_.dx == 1)  { g.drawPixel(cx + 2, cy - 1, COLOR_OFF); g.drawPixel(cx + 2, cy,     COLOR_OFF); }
    if (pac_.dx == -1) { g.drawPixel(cx - 2, cy - 1, COLOR_OFF); g.drawPixel(cx - 2, cy,     COLOR_OFF); }
    if (pac_.dy == -1) { g.drawPixel(cx - 1, cy - 2, COLOR_OFF); g.drawPixel(cx,     cy - 2, COLOR_OFF); }
    if (pac_.dy == 1)  { g.drawPixel(cx - 1, cy + 2, COLOR_OFF); g.drawPixel(cx,     cy + 2, COLOR_OFF); }
}

void PacmanGame::draw(Adafruit_GFX &g) const {
    // ---- Header ----
    char buf[16];
    g.setTextSize(1);
    g.setTextColor(COLOR_ON);
    snprintf(buf, sizeof buf, "%ld", static_cast<long>(score_));
    printAt(g, 0, 0, buf);

    // Mạng sống: vẽ chấm nhỏ
    for (int i = 0; i < lives_ && i < 5; i++)
        g.fillRect(128 - 4 - i * 6, 2, 3, 4, COLOR_ON);

    // ---- Bản đồ ----
    for (int row = 0; row < MAP_H; row++) {
        for (int col = 0; col < MAP_W; col++) {
            const int px = MAP_DX + col * TILE;
            const int py = MAP_DY + row * TILE;
            const uint8_t t = map_[row][col];
            if (t == T_WALL) {
                g.fillRect(px, py, TILE, TILE, COLOR_ON);
            } else if (t == T_DOT) {
                g.drawPixel(px + 2, py + 2, COLOR_ON);
            } else if (t == T_PELLET) {
                g.fillRect(px + 1, py + 1, 2, 2, COLOR_ON);
            }
            // T_EMPTY và T_GHOST: để trống
        }
    }

    // ---- Nhân vật ----
    for (int i = 0; i < NUM_GHOSTS; i++)
        drawGhost(g, ghosts_[i]);
    drawPac(g);

    // ---- Overlay ----
    if (phase_ == Phase::GameOver) {
        g.fillRect(14, 22, 100, 20, COLOR_OFF);
        g.drawRect(14, 22, 100, 20, COLOR_ON);
        printCentered(g, 26, "GAME OVER");
        snprintf(buf, sizeof buf, "SC:%ld", static_cast<long>(score_));
        printCentered(g, 36, buf);
    } else if (phase_ == Phase::Win) {
        g.fillRect(14, 22, 100, 20, COLOR_OFF);
        g.drawRect(14, 22, 100, 20, COLOR_ON);
        printCentered(g, 26, "YOU WIN!");
        printCentered(g, 36, "A: AGAIN");
    } else if (phase_ == Phase::Dying) {
        printCentered(g, 26, "X_X");
    }

    // Hiện thời gian sợ hãi còn lại (thanh nhỏ ở cuối màn hình)
    if (pelletTimer_ > 0.0f) {
        const int barW = static_cast<int>(pelletTimer_ / PELLET_DURATION * 40.0f);
        g.fillRect(44, 62, barW, 2, COLOR_ON);
    }
}
