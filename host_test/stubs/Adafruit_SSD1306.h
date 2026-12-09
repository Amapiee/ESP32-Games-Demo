#pragma once
#include <Adafruit_GFX.h>
#include <Wire.h>
#define SSD1306_SWITCHCAPVCC 0x02
#define SSD1306_WHITE 1
class Adafruit_SSD1306 : public Adafruit_GFX {
public:
    Adafruit_SSD1306(uint8_t w, uint8_t h, TwoWire *, int8_t) : Adafruit_GFX(w, h) {}
    bool begin(uint8_t, uint8_t) { return true; }
    void clearDisplay() { clearAll(); }
    void display() {}
    size_t println(const char *s) { return Print::println(s); }
};
