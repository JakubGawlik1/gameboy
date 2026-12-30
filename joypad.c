#include "joypad.h"

static uint8_t registers[1];

uint8_t joypad_read(uint16_t address) {
    if (address == JOYP) {
        return registers[0];
    }
    return 0xFF;
}

void joypad_write(uint16_t address, uint8_t value) {
    if (address == JOYP) {
        registers[0] = value;
    }
}
