#pragma once
#include <stdint.h>

#include "core/game.h"

// Lưu cài đặt vào NVS (giống "pin lưu game" của băng 90s).
void storageLoad(Game &g);      // nạp, kẹp giá trị về [min, max]
void storageSave(Game &g);
uint8_t storageLoadLastGame();
void storageSaveLastGame(uint8_t index);
