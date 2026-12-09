#pragma once
#include "FreeRTOS.h"
inline EventGroupHandle_t xEventGroupCreate() { return (EventGroupHandle_t)1; }
inline EventBits_t xEventGroupSetBits(EventGroupHandle_t, EventBits_t b) { return b; }
inline EventBits_t xEventGroupWaitBits(EventGroupHandle_t, EventBits_t, BaseType_t, BaseType_t, TickType_t) { return 0; }
