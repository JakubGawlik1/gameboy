#pragma once
#include <stdint.h>

#define JOYP 0xFF00

uint8_t joypad_read(uint16_t address);
void joypad_write(uint16_t address, uint8_t value);
