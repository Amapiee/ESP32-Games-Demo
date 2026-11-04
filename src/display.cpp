#include "display.h"

#include <string.h>

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>
#include "freertos/task.h"

namespace {

Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);

GFXcanvas1 *asCanvas(void *p) {
    return static_cast<GFXcanvas1 *>(p);
}

}  // namespace

DisplayCanvas::DisplayCanvas() : canvas_(new GFXcanvas1(SCREEN_W, SCREEN_H)) {
    GFXcanvas1 *c = asCanvas(canvas_);
    c->setTextColor(SSD1306_WHITE);
    c->setTextSize(1);
    c->setTextWrap(false);
}

DisplayCanvas::~DisplayCanvas() {
    delete asCanvas(canvas_);
    canvas_ = nullptr;
}

void DisplayCanvas::clear() {
    asCanvas(canvas_)->fillScreen(SSD1306_BLACK);
}

void DisplayCanvas::fillRect(int x, int y, int w, int h, bool on) {
    asCanvas(canvas_)->fillRect(x, y, w, h, on ? SSD1306_WHITE : SSD1306_BLACK);
}

void DisplayCanvas::fillCircle(int x, int y, int r, bool on) {
    asCanvas(canvas_)->fillCircle(x, y, r, on ? SSD1306_WHITE : SSD1306_BLACK);
}

void DisplayCanvas::drawRect(int x, int y, int w, int h, bool on) {
    asCanvas(canvas_)->drawRect(x, y, w, h, on ? SSD1306_WHITE : SSD1306_BLACK);
}

void DisplayCanvas::setCursor(int x, int y) {
    asCanvas(canvas_)->setCursor(x, y);
}

void DisplayCanvas::setTextSize(uint8_t size) {
    asCanvas(canvas_)->setTextSize(size);
}

void DisplayCanvas::print(const char *text) {
    asCanvas(canvas_)->print(text);
}

void DisplayCanvas::print(int value) {
    asCanvas(canvas_)->print(value);
}

void DisplayCanvas::println(const char *text) {
    asCanvas(canvas_)->println(text);
}

const uint8_t *DisplayCanvas::buffer() const {
    return asCanvas(canvas_)->getBuffer();
}

void DisplayCanvas::copyTo(uint8_t *dst) const {
    memcpy(dst, buffer(), FRAME_BYTES);
}

bool displayBegin() {
    Wire.begin(OLED_SDA, OLED_SCL);
    if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
        return false;
    }
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("ESP CONSOLE");
    display.println("booting...");
    display.display();
    return true;
}

void renderTask(void *parameter) {
    const auto *context = static_cast<const DisplayTaskContext *>(parameter);
    FramePacket frame{};
    for (;;) {
        if (xQueueReceive(context->frameQueue, &frame,
                          pdMS_TO_TICKS(RENDER_WAIT_MS)) == pdTRUE) {
            // Blit offscreen mono buffer onto the SSD1306 internal buffer.
            memcpy(display.getBuffer(), frame.pixels, FRAME_BYTES);
            display.display();
        }
        vTaskDelay(pdMS_TO_TICKS(RENDER_DELAY_MS));
    }
}
