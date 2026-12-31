#pragma once
#include <stdint.h>

#define LCDC 0xFF40
#define STAT 0xFF41
#define SCY  0xFF42
#define SCX  0xFF43
#define LY   0xFF44
#define LYC  0xFF45

#define BGP  0xFF47
#define OBP0 0xFF48
#define OBP1 0xFF49
#define WY   0xFF4A
#define WX   0xFF4B

enum PPUMode {
    PPU_HBLANK   = 0,
    PPU_VBLANK   = 1,
    PPU_OAM_SCAN = 2,
    PPU_DRAWING  = 3
};
void ppu_sync(uint32_t current_dot);
uint8_t ppu_read(uint16_t address);
void ppu_write(uint16_t address, uint8_t value);
