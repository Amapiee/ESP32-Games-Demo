#include "games/pong.h"

#include <Arduino.h>
#include <esp_system.h>
#include <math.h>

#include "controller.h"
#include "games/pong_config.h"

namespace pong_detail {

constexpr float kPi = 3.14159265f;

enum class PongMatchMode : uint8_t { Ai, Pvp };

struct PongState {
    PongMatchMode matchMode = PongMatchMode::Ai;
    float paddleY = 0;
    float aiPaddleY = 0;
    unsigned int playerScore = 0;
    unsigned int aiScore = 0;
    float ballX = 0;
    float ballY = 0;
    float ballVX = 0;
    float ballVY = 0;
    bool isPaused = false;
};

class PongGame final : public IGame {
public:
    const char *name() const override { return "PONG"; }

    void init() override {
        state_ = PongState{};
        state_.paddleY = SCREEN_H / 2.0f;
        state_.aiPaddleY = SCREEN_H / 2.0f;
        state_.matchMode = twoPlayer_ ? PongMatchMode::Pvp : PongMatchMode::Ai;
        resetBall();
        digitalWrite(LED_PIN, LOW);
    }

    void setTwoPlayer(bool enabled) { twoPlayer_ = enabled; }

    void update(float dt, const ControllerState &in) override {
        if (controllerPressed(in, ButtonId::Start)) {
            state_.isPaused = !state_.isPaused;
        }
        if (state_.isPaused) {
            return;
        }

        updatePlayer(in);
        if (state_.matchMode == PongMatchMode::Ai) {
            updateAI(dt);
        } else if (in.moveY != 0) {
            // Local PVP stub: second paddle uses digital Up/Down.
            const float step = AI_SPEED * dt * static_cast<float>(in.moveY);
            state_.aiPaddleY += step;
            const float halfPaddle = PADDLE_H / 2.0f;
            state_.aiPaddleY = fmaxf(halfPaddle,
                fminf(SCREEN_H - halfPaddle, state_.aiPaddleY));
        }
        updateBall(dt);
    }

    void draw(DisplayCanvas &g) override {
        g.clear();
        g.fillRect(
            PADDLE_X,
            static_cast<int>(state_.paddleY - PADDLE_H / 2.0f),
            PADDLE_W, PADDLE_H);
        g.fillRect(
            AI_PADDLE_X,
            static_cast<int>(state_.aiPaddleY - PADDLE_H / 2.0f),
            PADDLE_W, PADDLE_H);

        g.setTextSize(1);
        g.setCursor(34, 0);
        g.print(static_cast<int>(state_.playerScore));
        g.print(" : ");
        g.print(static_cast<int>(state_.aiScore));

        g.fillCircle(
            static_cast<int>(state_.ballX),
            static_cast<int>(state_.ballY), BALL_R);

        if (state_.isPaused) {
            g.setCursor(40, 28);
            g.print("PAUSE");
        }

        g.setCursor(0, 56);
        g.print(state_.matchMode == PongMatchMode::Ai ? "AI" : "PVP");
    }

private:
    PongState state_{};
    bool twoPlayer_ = false;

    void resetBall() {
        state_.ballX = SCREEN_W / 2.0f;
        state_.ballY = SCREEN_H / 2.0f;
        const float speed = static_cast<float>(
            SERVE_MIN_SPEED + (esp_random() % SERVE_SPEED_VARIATIONS));
        const float angleDeg = static_cast<float>(
            SERVE_MIN_ANGLE + (esp_random() % SERVE_ANGLE_VARIATIONS));
        const float angle = angleDeg * kPi / 180.0f;
        state_.ballVX = -speed * cosf(angle);
        state_.ballVY =
            speed * sinf(angle) * ((esp_random() & 1) ? 1.0f : -1.0f);
    }

    void updatePlayer(const ControllerState &in) {
        const float targetY = PLAYER_MIN_Y +
            (in.rawAxisY / ADC_MAX_VALUE) * (PLAYER_MAX_Y - PLAYER_MIN_Y);
        state_.paddleY = (1.0f - PLAYER_SMOOTHING) * state_.paddleY +
            PLAYER_SMOOTHING * targetY;
    }

    void updateAI(float dt) {
        const float target =
            state_.ballVX > 0 ? state_.ballY : SCREEN_H / 2.0f;
        const float error = target - state_.aiPaddleY;
        const float maxStep = AI_SPEED * dt;
        if (fabsf(error) > AI_DEADZONE) {
            state_.aiPaddleY += fmaxf(-maxStep, fminf(maxStep, error));
        }
        const float halfPaddle = PADDLE_H / 2.0f;
        state_.aiPaddleY = fmaxf(
            halfPaddle, fminf(SCREEN_H - halfPaddle, state_.aiPaddleY));
    }

    void updateBall(float dt) {
        state_.ballX += state_.ballVX * dt;
        state_.ballY += state_.ballVY * dt;

        if (state_.ballY <= BALL_R) {
            state_.ballY = BALL_R;
            state_.ballVY = fabsf(state_.ballVY);
        }
        if (state_.ballY >= SCREEN_H - 1 - BALL_R) {
            state_.ballY = SCREEN_H - 1 - BALL_R;
            state_.ballVY = -fabsf(state_.ballVY);
        }

        const float playerTop = state_.paddleY - PADDLE_H / 2.0f;
        const float playerBottom = state_.paddleY + PADDLE_H / 2.0f;
        if (state_.ballVX < 0 &&
            state_.ballX - BALL_R <= PADDLE_X + PADDLE_W &&
            state_.ballX + BALL_R >= PADDLE_X &&
            state_.ballY + BALL_R >= playerTop &&
            state_.ballY - BALL_R <= playerBottom) {
            state_.ballX = PADDLE_X + PADDLE_W + BALL_R;
            state_.ballVX = fabsf(state_.ballVX);
        }

        const float aiTop = state_.aiPaddleY - PADDLE_H / 2.0f;
        const float aiBottom = state_.aiPaddleY + PADDLE_H / 2.0f;
        if (state_.ballVX > 0 &&
            state_.ballX + BALL_R >= AI_PADDLE_X &&
            state_.ballX - BALL_R <= AI_PADDLE_X + PADDLE_W &&
            state_.ballY + BALL_R >= aiTop &&
            state_.ballY - BALL_R <= aiBottom) {
            state_.ballX = AI_PADDLE_X - BALL_R;
            state_.ballVX = -fabsf(state_.ballVX);
        }

        if (state_.ballX > SCREEN_W + BALL_R) {
            ++state_.playerScore;
            resetBall();
            Serial.println("Player scores!");
            digitalWrite(LED_PIN, HIGH);
        }
        if (state_.ballX < -BALL_R) {
            ++state_.aiScore;
            resetBall();
            Serial.println("AI scores!");
            digitalWrite(LED_PIN, HIGH);
        }
    }
};

PongGame gPong;

}  // namespace pong_detail

IGame *createPongGame() { return &pong_detail::gPong; }

void pongSetTwoPlayer(bool enabled) {
    pong_detail::gPong.setTwoPlayer(enabled);
}
