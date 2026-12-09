#include "core/registry.h"

#include "games/pacman.h"
#include "games/pong.h"
#include "games/tetris.h"

// ===== THÊM GAME MỚI =====
// 1. Khai báo đối tượng tĩnh (không dùng heap).
// 2. Thêm con trỏ vào bảng kGames.
// 3. Tạo file games/<tên>.h và games/<tên>.cpp kế thừa class Game.
namespace {
PongGame   pong;
TetrisGame tetris;
PacmanGame pacman;

Game *const kGames[] = {
    &pong,
    &tetris,
    &pacman,
};
} // namespace

uint8_t gameCount() {
    return static_cast<uint8_t>(sizeof(kGames) / sizeof(kGames[0]));
}

Game *gameAt(uint8_t index) {
    return index < gameCount() ? kGames[index] : nullptr;
}
