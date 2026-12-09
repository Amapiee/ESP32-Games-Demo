#pragma once
#include "core/game.h"

// Pong (người chơi trái vs máy phải), chuyển từ game.cpp gốc sang giao diện Game.
class PongGame : public Game {
public:
    PongGame();

    const char *id() const override { return "pong"; }
    const char *name() const override { return "PONG"; }
    const uint8_t *icon() const override;

    void enter() override;
    void update(const InputState &in, float dt) override;
    void draw(Adafruit_GFX &g) const override;

    uint8_t settingCount() const override { return SETTING_COUNT; }
    Setting *setting(uint8_t i) override { return i < SETTING_COUNT ? &settings_[i] : nullptr; }

    // Chỉ để test/debug
    int playerScore() const { return playerScore_; }
    int aiScore() const { return aiScore_; }
    bool isGameOver() const { return phase_ == Phase::GameOver; }
    void debugState(float &bx, float &by, float &py, float &ay) const {
        bx = ballX_; by = ballY_; py = paddleY_; ay = aiPaddleY_;
    }

private:
    enum class Phase : uint8_t { Playing, GameOver };
    enum SettingIndex : uint8_t { SET_CONTROL, SET_AI_LEVEL, SET_BALL_SPEED, SET_WIN_SCORE, SETTING_COUNT };

    void serve();
    void updatePlayer(const InputState &in, float dt);
    void updateAI(float dt);
    void updateBall(float dt);
    void checkWin();

    float paddleY_ = 0, aiPaddleY_ = 0;
    float ballX_ = 0, ballY_ = 0, ballVX_ = 0, ballVY_ = 0;
    int playerScore_ = 0, aiScore_ = 0;
    Phase phase_ = Phase::Playing;
    Setting settings_[SETTING_COUNT];
};
