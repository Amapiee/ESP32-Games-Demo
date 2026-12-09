#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "config.h"
#include "core/input.h"
#include "core/tasks.h"

// Vòng lặp trung tâm của máy: chu kỳ CỐ ĐỊNH bằng vTaskDelayUntil.
// Dùng vTaskDelayUntil thay vì vTaskDelay vì nó tính mốc thức dậy từ lần trước,
// nên thời gian xử lý mỗi vòng không cộng dồn thành trôi nhịp (drift). Nhờ vậy
// dt cố định GAME_DT_SECONDS luôn đúng và vật lý của mọi game ổn định.
void gameTask(void *parameter) {
    const auto *ctx = static_cast<const SharedContext *>(parameter);
    InputState in;
    TickType_t lastWake = xTaskGetTickCount();
    for (;;) {
        vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(GAME_PERIOD_MS));
        inputPoll(in);

        uint32_t events = 0;
        if (xSemaphoreTake(ctx->lock, portMAX_DELAY) == pdTRUE) {
            events = ctx->console->update(in, GAME_DT_SECONDS);
            xSemaphoreGive(ctx->lock);
        }
        if (events != 0) feedbackPost(events);   // ngoài mutex
    }
}
