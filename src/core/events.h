#pragma once
#include <stdint.h>

// Sự kiện do game/console phát ra, feedbackTask (LED, sau này là buzzer) tiêu thụ.
// EventGroup của FreeRTOS chỉ dùng được 24 bit thấp.
enum : uint32_t {
    EVT_HIT    = 1u << 0,   // bóng chạm vợt
    EVT_SCORE  = 1u << 1,   // có người ghi điểm
    EVT_WIN    = 1u << 2,   // kết thúc ván
    EVT_NAV    = 1u << 3,   // di chuyển con trỏ menu
    EVT_SELECT = 1u << 4,   // xác nhận hoặc mở menu
};
