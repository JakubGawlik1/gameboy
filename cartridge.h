#pragma once
#include <stdint.h>
#include "stdbool.h"


uint8_t get_header_checksum(void);
bool is_cartridge_supported(void);
bool is_header_checksum_valid(void);
uint8_t load_cartridge(const char* filename);

uint8_t cartridge_read(uint16_t address);
void cartridge_write(uint16_t address, uint8_t value);