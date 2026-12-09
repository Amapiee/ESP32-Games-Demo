#pragma once
#include <stdint.h>

// Bộ lọc chống dội: trạng thái chỉ đổi khi tín hiệu thô khác trạng thái hiện tại
// liên tục đủ `needed` mẫu. Tách riêng, không phụ thuộc phần cứng nên test được.
struct Debounce {
    bool stable = false;
    uint8_t counter = 0;

    // Trả về +1 nếu vừa nhấn, -1 nếu vừa nhả, 0 nếu không đổi.
    int8_t update(bool raw, uint8_t needed) {
        if (raw == stable) {
            counter = 0;
            return 0;
        }
        if (++counter < needed) return 0;
        stable = raw;
        counter = 0;
        return raw ? 1 : -1;
    }
};
