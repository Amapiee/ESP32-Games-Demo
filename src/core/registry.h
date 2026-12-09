#pragma once
#include <stdint.h>

#include "core/game.h"

uint8_t gameCount();
Game *gameAt(uint8_t index);   // nullptr nếu index vượt quá
