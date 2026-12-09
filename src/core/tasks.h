#pragma once
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#include "core/console.h"

// Dữ liệu dùng chung giữa gameTask và renderTask.
// `lock` là mutex (có kế thừa độ ưu tiên) bảo vệ toàn bộ Console, vì game nào
// cũng có trạng thái riêng nên không thể gửi bản sao qua queue như bản một game.
struct SharedContext {
    Console *console;
    SemaphoreHandle_t lock;
};

bool displayBegin();
bool feedbackBegin();
void feedbackPost(uint32_t eventBits);

void inputTask(void *parameter);     // quét nút, chống dội, đọc joystick
void gameTask(void *parameter);      // vòng lặp cố định 60 Hz: poll input, Console::update
void renderTask(void *parameter);    // vẽ và đẩy khung hình ra OLED
void feedbackTask(void *parameter);  // LED (và sau này buzzer) theo sự kiện
