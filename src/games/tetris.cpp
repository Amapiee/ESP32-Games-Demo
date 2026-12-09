#include "games/tetris.h"

#include <esp_system.h>
#include <stdio.h>
#include <string.h>

#include "config.h"
#include "core/events.h"
#include "core/gfx8.h"

namespace {

// PIECES[type][rotation][row] = 4-bit mask (bit3 = cột trái, bit0 = cột phải)
//   Ví dụ: 0xE = 1110 = 3 ô liên tiếp từ cột 0.
static const uint8_t PIECES[7][4][4] = {
    // 0: I
    {{ 0x0,0xF,0x0,0x0 },{ 0x2,0x2,0x2,0x2 },{ 0x0,0x0,0xF,0x0 },{ 0x4,0x4,0x4,0x4 }},
    // 1: O
    {{ 0x6,0x6,0x0,0x0 },{ 0x6,0x6,0x0,0x0 },{ 0x6,0x6,0x0,0x0 },{ 0x6,0x6,0x0,0x0 }},
    // 2: T
    {{ 0x4,0xE,0x0,0x0 },{ 0x8,0xC,0x8,0x0 },{ 0x0,0xE,0x4,0x0 },{ 0x4,0x6,0x4,0x0 }},
    // 3: S
    {{ 0x6,0xC,0x0,0x0 },{ 0x4,0x6,0x2,0x0 },{ 0x6,0xC,0x0,0x0 },{ 0x4,0x6,0x2,0x0 }},
    // 4: Z
    {{ 0xC,0x6,0x0,0x0 },{ 0x2,0x6,0x4,0x0 },{ 0xC,0x6,0x0,0x0 },{ 0x2,0x6,0x4,0x0 }},
    // 5: J
    {{ 0x8,0xE,0x0,0x0 },{ 0xC,0x8,0x8,0x0 },{ 0x0,0xE,0x2,0x0 },{ 0x4,0x4,0xC,0x0 }},
    // 6: L
    {{ 0x2,0xE,0x0,0x0 },{ 0x8,0x8,0xC,0x0 },{ 0x0,0xE,0x8,0x0 },{ 0xC,0x4,0x4,0x0 }},
};

// Tốc độ rơi theo level (giây/ô)
static const float LEVEL_INTERVALS[15] = {
    0.80f, 0.72f, 0.63f, 0.55f, 0.47f,
    0.38f, 0.30f, 0.22f, 0.13f, 0.10f,
    0.08f, 0.08f, 0.07f, 0.06f, 0.05f,
};

// Icon 16×16: hình chữ T và L ghép lại
static const uint8_t ICON_TETRIS[32] PROGMEM = {
    0xFF,0x00, 0x18,0x00, 0x18,0x00, 0x18,0x0E,
    0x18,0x08, 0x00,0x08, 0x00,0x0E, 0x00,0x02,
    0x00,0x02, 0xFC,0x02, 0x0C,0x0E, 0x0C,0x00,
    0x0C,0x00, 0xFC,0x00, 0x00,0x00, 0x00,0x00,
};

} // namespace

// ============================================================
TetrisGame::TetrisGame() = default;

const uint8_t *TetrisGame::icon() const { return ICON_TETRIS; }

uint8_t TetrisGame::randPiece() const {
    return static_cast<uint8_t>(esp_random() % 7);
}

float TetrisGame::levelInterval(uint8_t lv) const {
    if (lv < 1) lv = 1;
    uint8_t idx = lv <= 15 ? lv - 1 : 14;
    return LEVEL_INTERVALS[idx];
}

// ---- Vòng đời game ------------------------------------------------

void TetrisGame::enter() {
    memset(board_, 0, sizeof board_);
    score_        = 0;
    lines_        = 0;
    level_        = 1;
    fallTimer_    = 0.0f;
    fallInterval_ = levelInterval(1);
    phase_        = Phase::Playing;
    nextType_     = randPiece();
    spawnPiece();
}

void TetrisGame::spawnPiece() {
    pieceType_ = nextType_;
    pieceRot_  = 0;
    pieceX_    = static_cast<int8_t>(BOARD_W / 2 - 2);  // = 3
    pieceY_    = -1;   // hàng thứ 2 của mảnh sẽ hiện ở y=0
    nextType_  = randPiece();

    if (collides(pieceType_, pieceRot_, pieceX_, pieceY_)) {
        phase_ = Phase::GameOver;
        emit(EVT_WIN);
    }
}

// ---- Logic --------------------------------------------------------

bool TetrisGame::collides(uint8_t type, uint8_t rot, int8_t x, int8_t y) const {
    for (int row = 0; row < 4; row++) {
        const uint8_t mask = PIECES[type][rot][row];
        for (int col = 0; col < 4; col++) {
            if (!(mask & (0x8u >> col))) continue;
            const int bx = x + col;
            const int by = y + row;
            if (bx < 0 || bx >= BOARD_W || by >= BOARD_H) return true;
            if (by < 0) continue;  // trên bảng → chưa va chạm
            if (board_[by] & (1u << (BOARD_W - 1 - bx))) return true;
        }
    }
    return false;
}

void TetrisGame::lockPiece() {
    for (int row = 0; row < 4; row++) {
        const uint8_t mask = PIECES[pieceType_][pieceRot_][row];
        for (int col = 0; col < 4; col++) {
            if (!(mask & (0x8u >> col))) continue;
            const int by = pieceY_ + row;
            const int bx = pieceX_ + col;
            if (by >= 0 && by < BOARD_H && bx >= 0 && bx < BOARD_W)
                board_[by] |= (1u << (BOARD_W - 1 - bx));
        }
    }
    emit(EVT_HIT);
    clearLines();
    spawnPiece();
}

void TetrisGame::clearLines() {
    constexpr uint16_t FULL_ROW = (1u << BOARD_W) - 1;  // 0x3FF
    static const int16_t POINTS[5] = { 0, 100, 300, 500, 800 };
    int cleared = 0;
    for (int row = BOARD_H - 1; row >= 0; row--) {
        if (board_[row] == FULL_ROW) {
            for (int r = row; r > 0; r--) board_[r] = board_[r - 1];
            board_[0] = 0;
            cleared++;
            row++;  // kiểm tra lại cùng vị trí sau khi dịch
        }
    }
    if (cleared > 0) {
        score_ += POINTS[cleared > 4 ? 4 : cleared] * level_;
        lines_ += static_cast<uint16_t>(cleared);
        level_  = static_cast<uint8_t>(lines_ / 10 + 1);
        if (level_ > 15) level_ = 15;
        fallInterval_ = levelInterval(level_);
        emit(EVT_SCORE);
    }
}

// ---- Update -------------------------------------------------------

void TetrisGame::update(const InputState &in, float dt) {
    if (phase_ == Phase::GameOver) {
        if (in.wasPressed(BTN_A) || in.wasPressed(BTN_START)) enter();
        return;
    }

    // Di chuyển ngang
    if (in.wasPressed(BTN_LEFT)) {
        if (!collides(pieceType_, pieceRot_, pieceX_ - 1, pieceY_))
            pieceX_--;
    }
    if (in.wasPressed(BTN_RIGHT)) {
        if (!collides(pieceType_, pieceRot_, pieceX_ + 1, pieceY_))
            pieceX_++;
    }

    // Xoay (SRS đơn giản: thử thêm ±1 cột nếu bị chặn)
    if (in.wasPressed(BTN_A) || in.wasPressed(BTN_UP)) {
        const uint8_t nr = (pieceRot_ + 1) % 4;
        if (!collides(pieceType_, nr, pieceX_, pieceY_)) {
            pieceRot_ = nr;
        } else if (!collides(pieceType_, nr, pieceX_ - 1, pieceY_)) {
            pieceRot_ = nr; pieceX_--;
        } else if (!collides(pieceType_, nr, pieceX_ + 1, pieceY_)) {
            pieceRot_ = nr; pieceX_++;
        }
    }

    // Hard-drop (B): thả thẳng xuống
    if (in.wasPressed(BTN_B)) {
        while (!collides(pieceType_, pieceRot_, pieceX_, pieceY_ + 1))
            pieceY_++;
        lockPiece();
        fallTimer_ = 0.0f;
        return;
    }

    // Rơi tự động; DOWN giữ = soft-drop (nhanh hơn 8×)
    float interval = in.isHeld(BTN_DOWN)
                     ? (fallInterval_ * 0.12f < 0.05f ? 0.05f : fallInterval_ * 0.12f)
                     : fallInterval_;
    fallTimer_ += dt;
    if (fallTimer_ >= interval) {
        fallTimer_ = 0.0f;
        if (!collides(pieceType_, pieceRot_, pieceX_, pieceY_ + 1))
            pieceY_++;
        else
            lockPiece();
    }
}

// ---- Vẽ ----------------------------------------------------------

void TetrisGame::drawBlock(Adafruit_GFX &g, int px, int py, bool outline) const {
    if (outline)
        g.drawRect(px, py, CELL - 1, CELL - 1, COLOR_ON);
    else
        g.fillRect(px, py, CELL - 1, CELL - 1, COLOR_ON);
}

void TetrisGame::drawPieceAt(Adafruit_GFX &g, uint8_t type, uint8_t rot,
                               int8_t bx, int8_t by, bool ghost) const {
    for (int row = 0; row < 4; row++) {
        const uint8_t mask = PIECES[type][rot][row];
        for (int col = 0; col < 4; col++) {
            if (!(mask & (0x8u >> col))) continue;
            const int screenRow = by + row;
            if (screenRow < 0) continue;  // trên bảng
            const int px = BOARD_X + (bx + col) * CELL;
            const int py = BOARD_Y + screenRow * CELL;
            if (py < BOARD_Y || py >= SCREEN_H) continue;
            drawBlock(g, px, py, ghost);
        }
    }
}

void TetrisGame::draw(Adafruit_GFX &g) const {
    // Viền bảng
    g.drawRect(0, 0, BOARD_W * CELL + 2, SCREEN_H, COLOR_ON);

    // Các ô đã khóa
    for (int row = 0; row < BOARD_H; row++) {
        for (int col = 0; col < BOARD_W; col++) {
            if (board_[row] & (1u << (BOARD_W - 1 - col)))
                drawBlock(g, BOARD_X + col * CELL, BOARD_Y + row * CELL, false);
        }
    }

    if (phase_ == Phase::Playing) {
        // Ghost piece: bóng mờ cho biết vị trí rơi
        int8_t gy = pieceY_;
        while (!collides(pieceType_, pieceRot_, pieceX_, gy + 1) && gy < BOARD_H)
            gy++;
        if (gy > pieceY_)
            drawPieceAt(g, pieceType_, pieceRot_, pieceX_, gy, true);

        // Mảnh đang rơi
        drawPieceAt(g, pieceType_, pieceRot_, pieceX_, pieceY_, false);
    }

    // ---- Khu vực điểm (x = SCORE_X = 34) ----
    char buf[12];
    g.setTextSize(1);
    g.setTextColor(COLOR_ON);

    printAt(g, SCORE_X, 0,  "SCO");
    snprintf(buf, sizeof buf, "%ld", static_cast<long>(score_));
    printAt(g, SCORE_X, 10, buf);

    printAt(g, SCORE_X, 22, "LVL");
    snprintf(buf, sizeof buf, "%d", static_cast<int>(level_));
    printAt(g, SCORE_X, 32, buf);

    printAt(g, SCORE_X, 44, "NEXT");
    // Vẽ mảnh tiếp theo (ô 3×3 pixel, bắt đầu tại y=52)
    for (int row = 0; row < 4; row++) {
        const uint8_t mask = PIECES[nextType_][0][row];
        for (int col = 0; col < 4; col++) {
            if (mask & (0x8u >> col))
                g.fillRect(SCORE_X + col * CELL, 52 + row * CELL,
                           CELL - 1, CELL - 1, COLOR_ON);
        }
    }

    // Game-over overlay
    if (phase_ == Phase::GameOver) {
        g.fillRect(14, 20, 100, 24, COLOR_OFF);
        g.drawRect(14, 20, 100, 24, COLOR_ON);
        printCentered(g, 24, "GAME OVER");
        printCentered(g, 34, "A: RETRY");
    }
}
