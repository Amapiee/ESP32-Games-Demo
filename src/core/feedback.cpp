#include <Arduino.h>
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"

#include "config.h"
#include "core/events.h"
#include "core/tasks.h"

namespace {
EventGroupHandle_t gEvents = nullptr;
constexpr EventBits_t kFeedbackMask = EVT_HIT | EVT_SCORE | EVT_WIN;

void blink(uint8_t times, uint32_t onMs, uint32_t offMs) {
    for (uint8_t i = 0; i < times; ++i) {
        digitalWrite(LED_PIN, HIGH);
        vTaskDelay(pdMS_TO_TICKS(onMs));
        digitalWrite(LED_PIN, LOW);
        if (offMs > 0) vTaskDelay(pdMS_TO_TICKS(offMs));
    }
}
}  // namespace

bool feedbackBegin() {
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);
    gEvents = xEventGroupCreate();
    return gEvents != nullptr;
}

void feedbackPost(uint32_t eventBits) {
    if (gEvents != nullptr) {
        xEventGroupSetBits(gEvents, static_cast<EventBits_t>(eventBits) & kFeedbackMask);
    }
}

// Event group thay cho việc game tự digitalWrite: game không biết gì về LED,
// còn LED nháy bằng vTaskDelay ở task riêng nên không làm chậm vòng game.
// Muốn thêm âm thanh: chỉ cần xử lý thêm các bit EVT_* ở đây.
void feedbackTask(void * /*parameter*/) {
    for (;;) {
        const EventBits_t bits = xEventGroupWaitBits(
            gEvents, kFeedbackMask, pdTRUE, pdFALSE, portMAX_DELAY);
        if (bits & EVT_WIN)        blink(5, 120, 80);
        else if (bits & EVT_SCORE) blink(3, 60, 60);
        else if (bits & EVT_HIT)   blink(1, 20, 0);
    }
}
