#include "game.h"
#include "game_kernel.h"

#include <Arduino.h>
#include "freertos/task.h"

#include "config.h"
#include "controller.h"
#include "display.h"
#include "games/pong.h"
#include "games/stub_game.h"

namespace {

const GameEntry kGames[] = {
    {"PONG", createPongGame},
    {"SNAKE", createSnakeStub},
    {"BREAKOUT", createBreakoutStub},
};
constexpr uint8_t kGameCount =
    static_cast<uint8_t>(sizeof(kGames) / sizeof(kGames[0]));

SystemState systemState{};
DisplayCanvas canvas;
ControllerState lastInput{};

void returnToMenu() {
    systemState.active = nullptr;
    systemState.mode = SystemMode::Menu;
}

void launchSelected() {
    const GameEntry &entry = kGames[systemState.menuIndex];
    systemState.activeGameIndex = systemState.menuIndex;
    systemState.active = entry.factory();
    if (systemState.activeGameIndex == 0) {
        pongSetTwoPlayer(systemState.isTwoPlayer);
    }
    systemState.active->init();
    systemState.mode = SystemMode::Play;
}

void updateMenu(const ControllerState &in) {
    if (controllerPressed(in, ButtonId::Up)) {
        if (systemState.menuIndex == 0) {
            systemState.menuIndex = kGameCount - 1;
        } else {
            --systemState.menuIndex;
        }
    }
    if (controllerPressed(in, ButtonId::Down)) {
        systemState.menuIndex = (systemState.menuIndex + 1) % kGameCount;
    }

    // A on Pong row flips AI/PVP without launching.
    if (systemState.menuIndex == 0 && controllerPressed(in, ButtonId::A)) {
        systemState.isTwoPlayer = !systemState.isTwoPlayer;
        Serial.printf("Pong mode: %s\n",
                      systemState.isTwoPlayer ? "PVP" : "AI");
    }

    // Start launches any game; A launches stubs (not Pong — A = setting).
    const bool launch =
        controllerPressed(in, ButtonId::Start) ||
        (systemState.menuIndex != 0 && controllerPressed(in, ButtonId::A));
    if (launch) {
        launchSelected();
    }
}

void drawMenu(DisplayCanvas &g) {
    g.clear();
    g.setTextSize(1);
    g.setCursor(16, 0);
    g.println("ESP CONSOLE");
    g.setCursor(0, 10);
    g.println("--------------");

    for (uint8_t i = 0; i < kGameCount; ++i) {
        g.setCursor(0, 20 + static_cast<int>(i) * 10);
        g.print(i == systemState.menuIndex ? ">" : " ");
        g.print(kGames[i].title);
        if (i == 0) {
            g.print(systemState.isTwoPlayer ? "  PVP" : "  AI");
        }
    }

    g.setCursor(0, 56);
    g.print("A:set START:go");
}

void publishFrame(QueueHandle_t frameQueue) {
    FramePacket packet{};
    canvas.copyTo(packet.pixels);
    xQueueOverwrite(frameQueue, &packet);
}

}  // namespace

uint8_t kernelGameCount() { return kGameCount; }

const GameEntry *kernelGameAt(uint8_t index) {
    if (index >= kGameCount) {
        return nullptr;
    }
    return &kGames[index];
}

void gameBegin() {
    systemState = SystemState{};
    systemState.mode = SystemMode::Menu;
    Serial.println("ESP CONSOLE shell ready.");
}

void gameTask(void *parameter) {
    const auto *context = static_cast<const GameTaskContext *>(parameter);
    const TickType_t period = pdMS_TO_TICKS(GAME_PERIOD_MS);
    TickType_t lastWake = xTaskGetTickCount();

    for (;;) {
        vTaskDelayUntil(&lastWake, period);

        ControllerState input = lastInput;
        if (xQueueReceive(context->inputQueue, &input, 0) == pdTRUE) {
            lastInput = input;
        }

        if (systemState.mode == SystemMode::Menu) {
            updateMenu(input);
            drawMenu(canvas);
        } else {
            if (controllerPressed(input, ButtonId::Select)) {
                returnToMenu();
                drawMenu(canvas);
            } else if (systemState.active != nullptr) {
                systemState.active->update(GAME_DT_SECONDS, input);
                systemState.active->draw(canvas);
            } else {
                returnToMenu();
                drawMenu(canvas);
            }
        }

        publishFrame(context->frameQueue);
    }
}
