#pragma once
#include <Adafruit_GFX.h>
#include <string.h>

#include "config.h"

// Tiện ích vẽ cho màn 1-bit kiểu 8-bit. Font mặc định của Adafruit_GFX rộng 6 px
// (5 px chữ + 1 px cách) và cao 8 px ở cỡ chữ 1.
constexpr uint16_t COLOR_ON  = 1;
constexpr uint16_t COLOR_OFF = 0;

// Các hàm tiện ích vẽ chữ, căn giữa, căn phải, vẽ icon 16x16.
inline int textWidth(const char *s, int size = 1) { // Tính chiều rộng của chuỗi văn bản
    return static_cast<int>(strlen(s)) * 6 * size;
}

inline void printAt(Adafruit_GFX &g, int x, int y, const char *s, int size = 1) { // Tinh toán và vẽ chuỗi văn bản tại tọa độ (x, y) với cỡ chữ size
    g.setTextSize(size);
    g.setCursor(x, y);
    g.print(s);
}

inline void printCentered(Adafruit_GFX &g, int y, const char *s, int size = 1) { // Tinh toán và vẽ chuỗi văn bản căn giữa tại tọa độ y với cỡ chữ size
    printAt(g, (SCREEN_W - textWidth(s, size)) / 2, y, s, size);
}

inline void printRight(Adafruit_GFX &g, int xRight, int y, const char *s, int size = 1) { // Tinh toán và vẽ chuỗi văn bản căn phải tại tọa độ (xRight, y) với cỡ chữ size
    printAt(g, xRight - textWidth(s, size), y, s, size);
}

// Sprite 16x16, 1 bit/điểm, 2 byte mỗi hàng, bit cao là điểm bên trái.
inline void drawIcon16(Adafruit_GFX &g, int x, int y, const uint8_t *bits) {
    g.drawBitmap(x, y, bits, 16, 16, COLOR_ON);
}
