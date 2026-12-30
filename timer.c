#include "timer.h"

static uint8_t registers[TAC - DIV + 1u];

uint8_t timer_read(uint16_t address) {
    if (address >= DIV && address <= TAC) {
        return registers[address - DIV];
    }
    return 0xFF;
}

void timer_write(uint16_t address, uint8_t value) {
    if (address >= DIV && address <= TAC) {
        registers[address - DIV] = value;
    }
}
