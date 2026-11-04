#pragma once

#include <cstdint>

#include "controller.h"
#include "display.h"

// System shell modes (not per-game AI/PVP).
enum class SystemMode : uint8_t {
    Menu = 0,
    Play,
    Paused
};

struct IGame {
    virtual const char *name() const = 0;
    virtual void init() = 0;
    virtual void update(float dt, const ControllerState &in) = 0;
    virtual void draw(DisplayCanvas &g) = 0;
    virtual ~IGame() = default;
};

struct GameEntry {
    const char *title;
    IGame *(*factory)();
};

struct SystemState {
    SystemMode mode = SystemMode::Menu;
    uint8_t menuIndex = 0;
    uint8_t activeGameIndex = 0;
    bool isTwoPlayer = false;  // Pong setting; flipped on menu with A
    IGame *active = nullptr;
};

// Number of cartridges in the registry (defined in game_kernel.cpp).
uint8_t kernelGameCount();
const GameEntry *kernelGameAt(uint8_t index);
