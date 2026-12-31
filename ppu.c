#include "ppu.h"
#include <stdbool.h>

static uint8_t registers[WX - LCDC + 1u];
static uint32_t ppu_dots;

void ppu_sync(uint32_t current_dot) {
    // Track time only until PPU mode transitions are implemented.
    ppu_dots = current_dot;
}

static bool is_lcd_register(uint16_t address) {
    // OAM DMA at 0xFF46 belongs to the DMA module.
    return (address >= LCDC && address <= LYC) ||
           (address >= BGP && address <= WX);
}

uint8_t ppu_read(uint16_t address) {
    if (is_lcd_register(address)) {
        return registers[address - LCDC];
    }
    return 0xFF;
}

void ppu_write(uint16_t address, uint8_t value) {
    if (is_lcd_register(address)) {
        registers[address - LCDC] = value;
    }
}
