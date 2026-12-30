#pragma once
#include <stdint.h>

#define BANK 0xFF50

uint8_t boot_rom_read(uint16_t address);
void boot_rom_write(uint16_t address, uint8_t value);
