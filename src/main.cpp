#include <Arduino.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#include "config.h"
#include "core/console.h"
#include "core/input.h"
#include "core/tasks.h"
#include "network.h"

namespace {
// Lưu tĩnh: vẫn hợp lệ sau khi setup() kết thúc.
Console console;
SharedContext shared{};

void stopWithError(const char *message) {
    Serial.println(message);
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
}  // namespace

void setup() {
    Serial.begin(115200);

    inputBegin();
    if (!displayBegin()) stopWithError("OLED initialization failed!");
    if (!feedbackBegin()) stopWithError("Feedback init failed!");
    // networkBegin();   // chưa dùng; sau này thêm chế độ hai người

    console.begin();  // nạp cài đặt từ NVS và game chơi gần nhất

    shared.console = &console;
    shared.lock = xSemaphoreCreateMutex();   // mutex, không phải binary semaphore: có kế thừa độ ưu tiên
    if (shared.lock == nullptr) stopWithError("Mutex creation failed!");

    TaskHandle_t handles[4] = {nullptr, nullptr, nullptr, nullptr};
    const bool created =
        xTaskCreatePinnedToCore(inputTask, "Input", INPUT_STACK_BYTES, nullptr,
                                INPUT_PRIORITY, &handles[0], INPUT_CORE) == pdPASS &&
        xTaskCreatePinnedToCore(gameTask, "Game", GAME_STACK_BYTES, &shared,
                                GAME_PRIORITY, &handles[1], GAME_CORE) == pdPASS &&
        xTaskCreatePinnedToCore(renderTask, "Render", DISPLAY_STACK_BYTES, &shared,
                                DISPLAY_PRIORITY, &handles[2], DISPLAY_CORE) == pdPASS &&
        xTaskCreatePinnedToCore(feedbackTask, "Feedback", FEEDBACK_STACK_BYTES, nullptr,
                                FEEDBACK_PRIORITY, &handles[3], FEEDBACK_CORE) == pdPASS;

    if (!created) {
        for (TaskHandle_t h : handles) {
            if (h != nullptr) vTaskDelete(h);
        }
        stopWithError("Task creation failed!");
    }
    Serial.println("ESP-8BIT console started.");
}

void loop() {
    vTaskDelay(pdMS_TO_TICKS(1000));
}
