#include "boot_rom.h"

static uint8_t registers[1];

uint8_t boot_rom_read(uint16_t address) {
    if (address == BANK) {
        return registers[0];
    }
    return 0xFF;
}

void boot_rom_write(uint16_t address, uint8_t value) {
    if (address == BANK) {
        registers[0] = value;
    }
}
