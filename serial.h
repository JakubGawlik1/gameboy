#pragma once
#include <stdint.h>

#define SB 0xFF01
#define SC 0xFF02

uint8_t serial_read(uint16_t address);
void serial_write(uint16_t address, uint8_t value);
