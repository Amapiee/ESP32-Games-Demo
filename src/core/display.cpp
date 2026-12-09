#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "config.h"
#include "core/gfx8.h"
#include "core/tasks.h"

namespace {
Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);
}  // namespace

bool displayBegin() {
    Wire.begin(OLED_SDA, OLED_SCL);
    Wire.setClock(400000);   // 1 khung 128x64 = 1024 byte, ~23 ms ở 400 kHz
    if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
        return false;
    }
    display.clearDisplay();
    display.setTextColor(COLOR_ON);
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("ESP-8BIT starting...");
    display.display();
    return true;
}

void renderTask(void *parameter) {
    const auto *ctx = static_cast<const SharedContext *>(parameter);
    TickType_t lastWake = xTaskGetTickCount();
    for (;;) {
        // Giữ mutex chỉ trong lúc VẼ vào RAM (nhanh). Phần chậm là đẩy 1 KB qua I2C
        // thì làm bên ngoài mutex, để gameTask không bị chặn ~23 ms mỗi khung.
        if (xSemaphoreTake(ctx->lock, portMAX_DELAY) == pdTRUE) {
            display.clearDisplay();
            ctx->console->draw(display);
            xSemaphoreGive(ctx->lock);
        }
        display.display();
        vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(RENDER_PERIOD_MS));
    }
}
