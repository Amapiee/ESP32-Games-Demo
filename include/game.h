#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

// Kernel / game-loop task (system shell + active IGame).
struct GameTaskContext {
    QueueHandle_t inputQueue;   // ControllerState
    QueueHandle_t frameQueue;   // FramePacket
};

void gameBegin();
void gameTask(void *parameter);
