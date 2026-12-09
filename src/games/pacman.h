#pragma once
#include "core/game.h"
#include <stdint.h>

// Pac-Man đơn giản hóa: bản đồ 21×14 ô, 3 hồn ma (AI tham lam),
// viên năng lượng làm hồn ma sợ hãi, 3 mạng, tính điểm.
// Điều khiển: D-pad hoặc joystick để di chuyển.
class PacmanGame : public Game {
public:
    PacmanGame();

    const char *id()   const override { return "pacman"; }
    const char *name() const override { return "PAC-MAN"; }
    const uint8_t *icon() const override;

    void enter() override;
    void update(const InputState &in, float dt) override;
    void draw(Adafruit_GFX &g) const override;

private:
    // --- Bản đồ ---
    static constexpr int MAP_W  = 21;
    static constexpr int MAP_H  = 14;
    static constexpr int TILE   = 4;   // pixel mỗi ô
    // Căn giữa bản đồ theo chiều ngang; 8px đầu để hiển thị điểm
    static constexpr int MAP_DX = (128 - MAP_W * TILE) / 2;  // = 22
    static constexpr int MAP_DY = 8;

    // Loại ô
    static constexpr uint8_t T_WALL   = 0;
    static constexpr uint8_t T_DOT    = 1;
    static constexpr uint8_t T_PELLET = 2;
    static constexpr uint8_t T_EMPTY  = 3;  // lối đi, không có chấm
    static constexpr uint8_t T_GHOST  = 4;  // nhà hồn ma (chỉ hồn ma đi được)

    // --- Trạng thái Pac-Man ---
    struct Pac {
        int8_t x, y;      // ô hiện tại
        int8_t dx, dy;    // hướng hiện tại
        int8_t wdx, wdy;  // hướng mong muốn (từ input)
        float  moveTimer;
    };

    // --- Trạng thái hồn ma ---
    struct Ghost {
        int8_t x, y;
        int8_t dx, dy;
        bool   frightened;
        bool   eaten;      // đang quay về nhà
        bool   active;     // đã được thả ra ngoài
        float  moveTimer;
        float  releaseIn;  // giây còn lại trước khi được thả
    };

    static constexpr int NUM_GHOSTS = 3;

    uint8_t  map_[MAP_H][MAP_W]{};
    Pac      pac_{};
    Ghost    ghosts_[NUM_GHOSTS]{};

    int32_t  score_{0};
    uint8_t  lives_{3};
    uint16_t dotsLeft_{0};

    float    pelletTimer_{0.0f};   // thời gian sợ hãi còn lại
    uint8_t  ghostsEaten_{0};      // số hồn ma đã ăn trong 1 viên pellet
    float    deathTimer_{0.0f};    // đếm ngược khi chết (tạm dừng ngắn)

    enum class Phase : uint8_t { Playing, Dying, Win, GameOver };
    Phase phase_{Phase::Playing};

    // Giá trị bản đồ ban đầu (chỉ đọc)
    static const uint8_t INIT_MAP[MAP_H][MAP_W];

    // Hàm nội bộ
    void  resetPositions();
    uint16_t countDots() const;
    bool  canWalkPac(int x, int y) const;
    bool  canWalkGhost(int x, int y) const;
    void  movePac(float dt);
    void  moveGhosts(float dt);
    void  moveOneGhost(Ghost &g);
    void  moveGhostToward(Ghost &g, int tx, int ty);
    void  checkCollisions();
    void  drawGhost(Adafruit_GFX &g, const Ghost &gh) const;
    void  drawPac(Adafruit_GFX &g) const;
};
