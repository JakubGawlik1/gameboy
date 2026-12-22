#include "bus.h"

#define ROM_START 0x0
#define ROM_END 0x7FFF
#define VRAM_START 0x8000
#define VRAM_END 0x9FFF

#define WRAM_START 0xC000
#define WRAM_END 0xDFFF
#define ECHO_START 0xE000
#define ECHO_END 0xFDFF

#define OAM_START 0xFE00
#define OAM_END 0xFE9F
#define HRAM_START 0xFF80
#define HRAM_END 0xFFFE

enum MemorySector{
    NOT_VALID = 0,
    ROM_SECTOR,
    WRAM_SECTOR, VRAM_SECTOR, HRAM_SECTOR, OAM_SECTOR,
    ECHO_SECTOR
};


static uint8_t rom[ROM_END - ROM_START + 1u];
static uint8_t vram[VRAM_END - VRAM_START + 1u];
static uint8_t wram[WRAM_END - WRAM_START + 1u];
static uint8_t hram[HRAM_END - HRAM_START + 1u];
static uint8_t oam[OAM_END - OAM_START + 1u];

static inline enum MemorySector get_memory_sector(uint16_t address);

uint8_t bus_read(uint16_t address) {
    enum MemorySector sector = get_memory_sector(address);
    switch (sector) {
        case ROM_SECTOR:
            return rom[address - ROM_START];
        case VRAM_SECTOR:
            return vram[address - VRAM_START];
        case WRAM_SECTOR:
            return wram[address - WRAM_START];
        case ECHO_SECTOR:
            return wram[address - ECHO_START];
        case HRAM_SECTOR:
            return hram[address - HRAM_START];
        case OAM_SECTOR:
            return oam[address - OAM_START];
        default:
            return 0xFF;
    }
    

    
}

void bus_write(uint16_t address, uint8_t value) {
    enum MemorySector sector = get_memory_sector(address);
    switch (sector) {
        case ROM_SECTOR:
            break;
        case VRAM_SECTOR:
            vram[address - VRAM_START] = value;
            break;
        case WRAM_SECTOR:
            wram[address - WRAM_START] = value;
            break;
        case ECHO_SECTOR:
            wram[address - ECHO_START] = value;
            break;
        case HRAM_SECTOR:
            hram[address - HRAM_START] = value;
            break;
        case OAM_SECTOR:
            oam[address - OAM_START] = value;
            break;
        default:
            return;
    }
}

static inline enum MemorySector get_memory_sector(uint16_t address) {
    if ((address <= ROM_END)) {
        return ROM_SECTOR;
    }
    if ((address >= VRAM_START) && (address <= VRAM_END)) {
        return VRAM_SECTOR;
    }
    if ((address >= WRAM_START) && (address <= WRAM_END)) {
        return WRAM_SECTOR;
    }
    if ((address >= ECHO_START) && (address <= ECHO_END)) {
        return ECHO_SECTOR;
    }
    if ((address >= OAM_START) && (address <= OAM_END)) {
        return OAM_SECTOR;
    }
    if ((address >= HRAM_START) && (address <= HRAM_END)) {
        return HRAM_SECTOR;
    }
    
    return NOT_VALID;


}
