#pragma once
#include "core/game.h"

// Tetris kinh điển: 7 mảnh, 4 xoay, ghost piece, hard-drop.
// Điều khiển: LEFT/RIGHT di chuyển, UP/A xoay, DOWN soft-drop, B hard-drop.
class TetrisGame : public Game {
public:
    TetrisGame();

    const char *id()   const override { return "tetris"; }
    const char *name() const override { return "TETRIS"; }
    const uint8_t *icon() const override;

    void enter() override;
    void update(const InputState &in, float dt) override;
    void draw(Adafruit_GFX &g) const override;

private:
    // --- Hằng số bố cục màn hình ---
    static constexpr int BOARD_W = 10;   // ô ngang
    static constexpr int BOARD_H = 20;   // ô dọc
    static constexpr int CELL    = 3;    // pixel mỗi ô
    static constexpr int BOARD_X = 1;    // pixel bắt đầu vẽ ô (bên trong viền)
    static constexpr int BOARD_Y = 2;    // pixel bắt đầu vẽ ô (bên trong viền)
    static constexpr int SCORE_X = BOARD_W * CELL + 4;  // x khu vực điểm (= 34)

    enum class Phase : uint8_t { Playing, GameOver };

    // board_[row]: bit 9 = cột trái nhất, bit 0 = cột phải nhất
    uint16_t board_[BOARD_H]{};

    uint8_t  pieceType_{0};   // 0-6
    uint8_t  pieceRot_{0};    // 0-3
    int8_t   pieceX_{3};      // cột trên bàn
    int8_t   pieceY_{-1};     // hàng trên bàn (âm = trên màn hình)
    uint8_t  nextType_{0};

    int32_t  score_{0};
    uint16_t lines_{0};
    uint8_t  level_{1};

    float    fallTimer_{0.0f};
    float    fallInterval_{0.8f};
    Phase    phase_{Phase::Playing};

    bool collides(uint8_t type, uint8_t rot, int8_t x, int8_t y) const;
    void lockPiece();
    void clearLines();
    void spawnPiece();
    void drawBlock(Adafruit_GFX &g, int px, int py, bool outline) const;
    void drawPieceAt(Adafruit_GFX &g, uint8_t type, uint8_t rot,
                     int8_t bx, int8_t by, bool ghost) const;
    float levelInterval(uint8_t lv) const;
    uint8_t randPiece() const;
};
