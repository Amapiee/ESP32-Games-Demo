#include "network.h"
#include <esp_now.h>
#include <WiFi.h>
#include "freertos/queue.h"

// ── Điền MAC của ESP kia vào đây ──────────────────────────────
// Để tìm MAC: thêm Serial.println(WiFi.macAddress()) vào setup()
// rồi nạp firmware trống, mở Serial Monitor, ghi lại địa chỉ.
#ifdef ROLE_MASTER
const uint8_t PEER_MAC[6] = {0xAA,0xBB,0xCC,0xDD,0xEE,0xFF}; // MAC của P2
#else
const uint8_t PEER_MAC[6] = {0x11,0x22,0x33,0x44,0x55,0x66}; // MAC của P1
#endif

// Queue nội bộ: callback ISR nhét vào, game task đọc ra
static QueueHandle_t rxQueue = nullptr;

struct RawPacket { uint8_t data[32]; uint8_t len; };

static void onRecv(const esp_now_recv_info_t* /*info*/,
                   const uint8_t* data, int len) {
    if (!rxQueue || len > 32) return;
    RawPacket pkt;
    memcpy(pkt.data, data, len);
    pkt.len = len;
    // Gửi vào queue từ ISR context — dùng FromISR variant
    BaseType_t woken = pdFALSE;
    xQueueSendFromISR(rxQueue, &pkt, &woken);
    if (woken) portYIELD_FROM_ISR();
}

void networkBegin() {
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    esp_now_init();

    rxQueue = xQueueCreate(8, sizeof(RawPacket));

    // Đăng ký peer
    esp_now_peer_info_t peer{};
    memcpy(peer.peer_addr, PEER_MAC, 6);
    peer.channel = 0;
    peer.encrypt = false;
    esp_now_add_peer(&peer);

    esp_now_register_recv_cb(onRecv);
}

bool networkSend(const void* data, size_t len) {
    return esp_now_send(PEER_MAC,
                        static_cast<const uint8_t*>(data),
                        len) == ESP_OK;
}

// Game task gọi hàm này để đọc gói tin mới nhất (non-blocking)
bool networkRecv(void* out, uint8_t maxLen, uint8_t* outLen) {
    if (!rxQueue) return false;
    RawPacket pkt;
    if (xQueueReceive(rxQueue, &pkt, 0) != pdTRUE) return false;
    uint8_t copyLen = pkt.len < maxLen ? pkt.len : maxLen;
    memcpy(out, pkt.data, copyLen);
    *outLen = copyLen;
    return true;
}