#include "serial.h"

static uint8_t registers[SC - SB + 1u];

uint8_t serial_read(uint16_t address) {
    if (address >= SB && address <= SC) {
        return registers[address - SB];
    }
    return 0xFF;
}

void serial_write(uint16_t address, uint8_t value) {
    if (address >= SB && address <= SC) {
        registers[address - SB] = value;
    }
}
