#include <Arduino.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#include "config.h"
#include "controller.h"
#include "display.h"
#include "game.h"
#include "input.h"
#include "network.h"

namespace {
InputTaskContext inputContext{};
GameTaskContext gameContext{};
DisplayTaskContext displayContext{};

void stopWithError(const char *message) {
    Serial.println(message);
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
}  // namespace

void setup() {
    Serial.begin(115200);
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);

    inputBegin();
    if (!displayBegin()) {
        stopWithError("OLED initialization failed!");
    }
    networkBegin();

    const QueueHandle_t inputQueue =
        xQueueCreate(1, sizeof(ControllerState));
    const QueueHandle_t frameQueue =
        xQueueCreate(1, sizeof(FramePacket));
    if (inputQueue == nullptr || frameQueue == nullptr) {
        stopWithError("Queue creation failed!");
    }

    inputContext.inputQueue = inputQueue;
    gameContext.inputQueue = inputQueue;
    gameContext.frameQueue = frameQueue;
    displayContext.frameQueue = frameQueue;
    gameBegin();

    TaskHandle_t inputHandle = nullptr;
    TaskHandle_t gameHandle = nullptr;
    TaskHandle_t displayHandle = nullptr;
    const bool created =
        xTaskCreatePinnedToCore(
            inputTask, "InputTask", INPUT_STACK_BYTES, &inputContext,
            INPUT_PRIORITY, &inputHandle, INPUT_CORE) == pdPASS &&
        xTaskCreatePinnedToCore(
            gameTask, "GameTask", GAME_STACK_BYTES, &gameContext,
            GAME_PRIORITY, &gameHandle, GAME_CORE) == pdPASS &&
        xTaskCreatePinnedToCore(
            renderTask, "RenderTask", DISPLAY_STACK_BYTES, &displayContext,
            DISPLAY_PRIORITY, &displayHandle, DISPLAY_CORE) == pdPASS;

    if (!created) {
        if (inputHandle != nullptr) {
            vTaskDelete(inputHandle);
        }
        if (gameHandle != nullptr) {
            vTaskDelete(gameHandle);
        }
        if (displayHandle != nullptr) {
            vTaskDelete(displayHandle);
        }
        stopWithError("Task creation failed!");
    }
    Serial.println("ESP CONSOLE tasks started.");
}

void loop() {
    vTaskDelay(pdMS_TO_TICKS(1000));
}
