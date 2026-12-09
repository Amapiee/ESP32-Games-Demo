#include "games/pong.h"

#include <Arduino.h>
#include <esp_system.h>
#include <math.h>
#include <stdio.h>

#include "pong.h"
#include "config.h"
#include "core/events.h"
#include "core/gfx8.h"

namespace {
// ----- Hằng số RIÊNG của Pong (ví dụ; hãy chép giá trị từ config.h cũ của bạn) -----
constexpr int   PADDLE_W = 3;
constexpr int   PADDLE_H = 14;
constexpr int   PADDLE_X = 4;
constexpr int   AI_PADDLE_X = SCREEN_W - 4 - PADDLE_W;
constexpr int   BALL_R = 2;
constexpr float PLAYER_MIN_Y = PADDLE_H / 2.0f;
constexpr float PLAYER_MAX_Y = SCREEN_H - PADDLE_H / 2.0f;
constexpr float PLAYER_SMOOTHING = 0.35f;
constexpr float PLAYER_BUTTON_SPEED = 70.0f;   // px/s khi điều khiển bằng nút
constexpr float AI_SPEED = 55.0f;
constexpr float AI_DEADZONE = 2.0f;
constexpr int   SERVE_MIN_SPEED = 55;
constexpr int   SERVE_SPEED_VARIATIONS = 25;
constexpr int   SERVE_MIN_ANGLE = 15;
constexpr int   SERVE_ANGLE_VARIATIONS = 30;
constexpr int   TOP_MARGIN = 10;               // chừa chỗ cho điểm số

const char *const kControlLabels[]  = {"STICK", "BUTTONS"};
const char *const kLevelLabels[]    = {"EASY", "NORMAL", "HARD"};
const char *const kBallLabels[]     = {"SLOW", "NORMAL", "FAST"};
const float kAiMultiplier[]   = {0.7f, 1.0f, 1.4f};
const float kBallMultiplier[] = {0.75f, 1.0f, 1.35f};

// Icon 16x16: hai vợt và quả bóng
const uint8_t ICON_PONG[32] PROGMEM = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x60, 0x00,
    0x60, 0x06, 0x60, 0x06, 0x60, 0x06, 0x61, 0x86,
    0x61, 0x86, 0x60, 0x06, 0x60, 0x06, 0x60, 0x06,
    0x00, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
int clampIndex(int v, int hi) { return v < 0 ? 0 : (v > hi ? hi : v); }
}  // namespace

PongGame::PongGame()
    : settings_{
          {"CONTROL",    0, 0, 1, 1, kControlLabels},
          {"AI LEVEL",   1, 0, 2, 1, kLevelLabels},
          {"BALL SPEED", 1, 0, 2, 1, kBallLabels},
          {"WIN SCORE",  7, 3, 15, 2, nullptr},
      } {}

const uint8_t *PongGame::icon() const { return ICON_PONG; }

void PongGame::enter() {
    paddleY_ = SCREEN_H / 2.0f;
    aiPaddleY_ = SCREEN_H / 2.0f;
    playerScore_ = 0;
    aiScore_ = 0;
    phase_ = Phase::Playing;
    serve();
}

void PongGame::serve() {
    const float mult = kBallMultiplier[clampIndex(settings_[SET_BALL_SPEED].value, 2)];
    const float speed = static_cast<float>(SERVE_MIN_SPEED + esp_random() % SERVE_SPEED_VARIATIONS) * mult;
    constexpr float degToRad = 0.0174532925f;
    const float angle = (SERVE_MIN_ANGLE + esp_random() % SERVE_ANGLE_VARIATIONS) * degToRad;
    const float directionY = (esp_random() & 1U) ? 1.0f : -1.0f;

    ballX_ = SCREEN_W / 2.0f;
    ballY_ = SCREEN_H / 2.0f;
    // Giữ nguyên bản gốc: luôn giao bóng về phía người chơi bên trái.
    ballVX_ = -speed * cosf(angle);
    ballVY_ = directionY * speed * sinf(angle);
}

void PongGame::update(const InputState &in, float dt) {
    if (phase_ == Phase::GameOver) {
        if (in.wasPressed(BTN_A)) enter();   // chơi lại, cài đặt giữ nguyên
        return;
    }
    updatePlayer(in, dt);
    updateAI(dt);
    updateBall(dt);
    checkWin();
}

void PongGame::updatePlayer(const InputState &in, float dt) {
    if (settings_[SET_CONTROL].value == 0) {
        // Joystick: vị trí tuyệt đối như bản gốc, làm mượt bằng bộ lọc bậc một
        const float targetY = PLAYER_MIN_Y +
            (in.joyY / ADC_MAX_VALUE) * (PLAYER_MAX_Y - PLAYER_MIN_Y);
        paddleY_ = (1.0f - PLAYER_SMOOTHING) * paddleY_ + PLAYER_SMOOTHING * targetY;
    } else {
        // Nút: tốc độ cố định, để chơi được cả khi chưa nối joystick
        float dir = 0.0f;
        if (in.isHeld(BTN_UP))   dir -= 1.0f;
        if (in.isHeld(BTN_DOWN)) dir += 1.0f;
        paddleY_ = clampf(paddleY_ + dir * PLAYER_BUTTON_SPEED * dt, PLAYER_MIN_Y, PLAYER_MAX_Y);
    }
}

void PongGame::updateAI(float dt) {
    const float speed = AI_SPEED * kAiMultiplier[clampIndex(settings_[SET_AI_LEVEL].value, 2)];
    const float target = ballVX_ > 0 ? ballY_ : SCREEN_H / 2.0f;
    const float error = target - aiPaddleY_;
    const float maxStep = speed * dt;
    if (fabsf(error) > AI_DEADZONE) {
        aiPaddleY_ += fmaxf(-maxStep, fminf(maxStep, error));
    }
    const float half = PADDLE_H / 2.0f;
    aiPaddleY_ = fmaxf(half, fminf(SCREEN_H - half, aiPaddleY_));
}

void PongGame::updateBall(float dt) {
    ballX_ += ballVX_ * dt;
    ballY_ += ballVY_ * dt;

    if (ballY_ <= BALL_R) {
        ballY_ = BALL_R;
        ballVY_ = fabsf(ballVY_);
    }
    if (ballY_ >= SCREEN_H - 1 - BALL_R) {
        ballY_ = SCREEN_H - 1 - BALL_R;
        ballVY_ = -fabsf(ballVY_);
    }

    const float playerTop = paddleY_ - PADDLE_H / 2.0f;
    const float playerBottom = paddleY_ + PADDLE_H / 2.0f;
    if (ballVX_ < 0 &&
        ballX_ - BALL_R <= PADDLE_X + PADDLE_W &&
        ballX_ + BALL_R >= PADDLE_X &&
        ballY_ + BALL_R >= playerTop &&
        ballY_ - BALL_R <= playerBottom) {
        ballX_ = PADDLE_X + PADDLE_W + BALL_R;
        ballVX_ = fabsf(ballVX_);
        emit(EVT_HIT);
    }

    const float aiTop = aiPaddleY_ - PADDLE_H / 2.0f;
    const float aiBottom = aiPaddleY_ + PADDLE_H / 2.0f;
    if (ballVX_ > 0 &&
        ballX_ + BALL_R >= AI_PADDLE_X &&
        ballX_ - BALL_R <= AI_PADDLE_X + PADDLE_W &&
        ballY_ + BALL_R >= aiTop &&
        ballY_ - BALL_R <= aiBottom) {
        ballX_ = AI_PADDLE_X - BALL_R;
        ballVX_ = -fabsf(ballVX_);
        emit(EVT_HIT);
    }

    // Ghi điểm: game chỉ phát sự kiện, việc nháy LED do feedbackTask lo.
    if (ballX_ > SCREEN_W + BALL_R) {
        ++playerScore_;
        serve();
        emit(EVT_SCORE);
    }
    if (ballX_ < -BALL_R) {
        ++aiScore_;
        serve();
        emit(EVT_SCORE);
    }
}

void PongGame::checkWin() {
    const int target = settings_[SET_WIN_SCORE].value;
    if (playerScore_ >= target || aiScore_ >= target) {
        phase_ = Phase::GameOver;
        emit(EVT_WIN);
    }
}

void PongGame::draw(Adafruit_GFX &g) const {
    g.setTextSize(1);
    g.setTextColor(COLOR_ON);

    // Đường giữa nét đứt kiểu Pong cổ điển
    for (int y = TOP_MARGIN; y < SCREEN_H; y += 6) {
        g.drawFastVLine(SCREEN_W / 2, y, 3, COLOR_ON);
    }
    g.fillRect(PADDLE_X, static_cast<int>(paddleY_ - PADDLE_H / 2.0f), PADDLE_W, PADDLE_H, COLOR_ON);
    g.fillRect(AI_PADDLE_X, static_cast<int>(aiPaddleY_ - PADDLE_H / 2.0f), PADDLE_W, PADDLE_H, COLOR_ON);

    char buf[16];
    snprintf(buf, sizeof buf, "%d : %d", playerScore_, aiScore_);
    printCentered(g, 0, buf);

    g.fillCircle(static_cast<int>(ballX_), static_cast<int>(ballY_), BALL_R, COLOR_ON);

    if (phase_ == Phase::GameOver) {
        g.fillRect(24, 20, 80, 26, COLOR_OFF);
        g.drawRect(24, 20, 80, 26, COLOR_ON);
        printCentered(g, 24, playerScore_ > aiScore_ ? "YOU WIN!" : "AI WINS");
        printCentered(g, 35, "A:AGAIN");
    }
}
