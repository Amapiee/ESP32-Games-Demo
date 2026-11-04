#pragma once

#include "config.h"

constexpr int PADDLE_X = 4;
constexpr int PADDLE_W = 3;
constexpr int PADDLE_H = 14;
constexpr int BALL_R = 2;
constexpr int AI_PADDLE_X = SCREEN_W - PADDLE_X - PADDLE_W;

constexpr float AI_SPEED = 32.0f;
constexpr float AI_DEADZONE = 3.0f;
constexpr float PLAYER_MIN_Y = 8.0f;
constexpr float PLAYER_MAX_Y = 56.0f;
constexpr float PLAYER_SMOOTHING = 0.3f;
constexpr uint32_t SERVE_MIN_SPEED = 50;
constexpr uint32_t SERVE_SPEED_VARIATIONS = 20;  // 50..69 px/s
constexpr uint32_t SERVE_MIN_ANGLE = 20;
constexpr uint32_t SERVE_ANGLE_VARIATIONS = 31;  // 20..50 deg
