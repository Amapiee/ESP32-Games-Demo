#pragma once
#include <stdint.h>
#include <stdlib.h>
inline uint32_t esp_random() { return static_cast<uint32_t>(rand()) ^ (static_cast<uint32_t>(rand()) << 16); }
