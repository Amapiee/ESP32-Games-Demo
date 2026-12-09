#pragma once
#include <stdint.h>

// MAC address của ESP kia — đọc bằng lệnh dưới, điền vào đây
// Master (P1): esp_read_mac() rồi in ra Serial
// Slave  (P2): tương tự
extern const uint8_t PEER_MAC[6];

void networkBegin();   // gọi trong setup()
bool networkSend(const void* data, size_t len);  // gửi đến peer
// Callback khi nhận — game task đọc qua queue, không xử lý trong ISR