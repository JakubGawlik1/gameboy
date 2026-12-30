#include "bus.h"
#include "cartridge.h"
#include "memory_map.h"
#include "interrupts.h"
#include "io.h"


enum MemorySector{
    NOT_VALID = 0,
    ROM_SECTOR,
    WRAM_SECTOR,
    ERAM_SECTOR, 
    VRAM_SECTOR,
    HRAM_SECTOR,
    ECHO_SECTOR,
    OAM_SECTOR,
    INTERRUPT_SECTOR,
    IO_SECTOR
};


static uint8_t vram[VRAM_END - VRAM_START + 1u];
static uint8_t wram[WRAM_END - WRAM_START + 1u];
static uint8_t hram[HRAM_END - HRAM_START + 1u];
static uint8_t oam[OAM_END - OAM_START + 1u];

static inline enum MemorySector get_memory_sector(uint16_t address);

uint8_t bus_read(uint16_t address) {
    enum MemorySector sector = get_memory_sector(address);
    switch (sector) {
        case ROM_SECTOR:
        case ERAM_SECTOR:
            return cartridge_read(address);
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
        case IO_SECTOR:
            return io_read(address);
        case INTERRUPT_SECTOR:
            return get_IE();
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
        case ERAM_SECTOR:
            cartridge_write(address, value);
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
        case IO_SECTOR:
            io_write(address, value);
            break;
        case INTERRUPT_SECTOR:
            write_IE(value);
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
    if ((address >= ERAM_START) && (address <= ERAM_END)) {
        return ERAM_SECTOR;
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
    if ((address >= IO_START) && (address <= IO_END)){
        return IO_SECTOR;
    }
    if (address == INTERRUPT_ENABLE_REGISTER) {
        return INTERRUPT_SECTOR;
    }
    
    return NOT_VALID;


}
