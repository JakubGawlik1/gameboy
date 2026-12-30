#pragma once
#include <stdint.h>

#define DIV  0xFF04
#define TIMA 0xFF05
#define TMA  0xFF06
#define TAC  0xFF07

uint8_t timer_read(uint16_t address);
void timer_write(uint16_t address, uint8_t value);
