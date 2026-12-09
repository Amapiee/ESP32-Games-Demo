#pragma once
#include <Arduino.h>
#include <string>
#include <vector>

// Stub chạy trên PC: framebuffer 128x64, lớp chữ vẽ khối 5x7 và ghi log từng đoạn chữ.
class Adafruit_GFX : public Print {
public:
    struct Run { int x, y, size; std::string text; uint16_t color; };
    Adafruit_GFX(int16_t w, int16_t h) : w_(w), h_(h), px_(static_cast<size_t>(w) * h, 0) {}
    virtual ~Adafruit_GFX() {}

    void drawPixel(int16_t x, int16_t y, uint16_t c) {
        if (x < 0 || y < 0 || x >= w_ || y >= h_) return;
        px_[static_cast<size_t>(y) * w_ + x] = c ? 1 : 0;
    }
    void fillScreen(uint16_t c) { for (auto &p : px_) p = c ? 1 : 0; runs_.clear(); }
    void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) {
        for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) drawPixel(x + i, y + j, c);
    }
    void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t c) { fillRect(x, y, 1, h, c); }
    void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c) { fillRect(x, y, w, 1, c); }
    void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) {
        drawFastHLine(x, y, w, c); drawFastHLine(x, y + h - 1, w, c);
        drawFastVLine(x, y, h, c); drawFastVLine(x + w - 1, y, h, c);
    }
    void fillCircle(int16_t x0, int16_t y0, int16_t r, uint16_t c) {
        for (int y = -r; y <= r; ++y) for (int x = -r; x <= r; ++x)
            if (x * x + y * y <= r * r) drawPixel(x0 + x, y0 + y, c);
    }
    void drawBitmap(int16_t x, int16_t y, const uint8_t bitmap[], int16_t w, int16_t h, uint16_t c) {
        const int bpr = (w + 7) / 8;
        for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i)
            if (bitmap[j * bpr + i / 8] & (128 >> (i & 7))) drawPixel(x + i, y + j, c);
    }
    void setCursor(int16_t x, int16_t y) { cx_ = x; cy_ = y; newRun_ = true; }
    void setTextSize(uint8_t s) { size_ = s; }
    void setTextColor(uint16_t c) { color_ = c; }
    void setTextWrap(bool) {}
    int16_t width() const { return w_; }
    int16_t height() const { return h_; }

    size_t write(uint8_t ch) override {
        if (newRun_) { runs_.push_back(Run{cx_, cy_, size_, "", color_}); newRun_ = false; }
        runs_.back().text.push_back(static_cast<char>(ch));
        if (ch != ' ') {
            for (int j = 0; j < 7 * size_; ++j) for (int i = 0; i < 5 * size_; ++i) {
                int x = cx_ + i, y = cy_ + j;
                if (x < 0 || y < 0 || x >= w_ || y >= h_) continue;
                px_[static_cast<size_t>(y) * w_ + x] = color_ ? 2 : 0;
            }
        }
        cx_ += 6 * size_;
        return 1;
    }

    const std::vector<Run> &runs() const { return runs_; }
    void clearAll() { for (auto &p : px_) p = 0; runs_.clear(); }
    uint8_t pixel(int x, int y) const { return px_[static_cast<size_t>(y) * w_ + x]; }

protected:
    int16_t w_, h_;
    std::vector<uint8_t> px_;
    std::vector<Run> runs_;
    int cx_ = 0, cy_ = 0, size_ = 1;
    uint16_t color_ = 1;
    bool newRun_ = true;
};
