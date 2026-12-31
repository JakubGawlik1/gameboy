#include "sync.h"
#include "ppu.h"
#include "memory_map.h"


bool requires_ppu_sync(uint16_t address) {
    if ((address >= VRAM_START) && (address <= VRAM_END)) {
        return true;
    }
    if ((address >= OAM_START) && (address <= OAM_END)) {
        return true;
    }
    if ((address >= LCDC) && (address <= WX)) {
        return true;
    }
    if (address == INTERRUPT_FLAG_REGISTER) {
        return true;
    }

    return false;

}
bool cpu_can_access(uint16_t address) {
    uint8_t mode = (ppu_read(STAT) & 0x03);

    switch (mode) {
        case PPU_HBLANK:
        case PPU_VBLANK:
            return true;
        case PPU_DRAWING:
            if ((address >= VRAM_START) && (address) <= VRAM_END) {
                return false;
            }

    }
    if ((address >= OAM_START) && (address) <= OAM_END) {
        return false;
    }
    return true;


}
