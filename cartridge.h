#pragma once
#include <stdint.h>

uint8_t load_cartridge(const char* filename);

uint8_t cartridge_read(uint16_t address);
void cartridge_write(uint16_t address, uint8_t value);