#pragma once

#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#include "config.h"

// Offscreen 1-bit canvas games draw into. Only renderTask talks to the OLED.
class DisplayCanvas {
public:
    DisplayCanvas();
    ~DisplayCanvas();

    DisplayCanvas(const DisplayCanvas &) = delete;
    DisplayCanvas &operator=(const DisplayCanvas &) = delete;

    void clear();
    void fillRect(int x, int y, int w, int h, bool on = true);
    void fillCircle(int x, int y, int r, bool on = true);
    void drawRect(int x, int y, int w, int h, bool on = true);
    void setCursor(int x, int y);
    void setTextSize(uint8_t size);
    void print(const char *text);
    void print(int value);
    void println(const char *text);

    const uint8_t *buffer() const;
    void copyTo(uint8_t *dst) const;

private:
    // Opaque Adafruit GFXcanvas1*; kept out of the header to limit includes.
    void *canvas_;
};

struct FramePacket {
    uint8_t pixels[FRAME_BYTES];
};

struct DisplayTaskContext {
    QueueHandle_t frameQueue;  // FramePacket
};

bool displayBegin();
// parameter must point to a DisplayTaskContext that outlives the task.
void renderTask(void *parameter);
