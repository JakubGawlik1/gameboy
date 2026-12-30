#include "io.h"
#include "apu.h"
#include "boot_rom.h"
#include "dma.h"
#include "interrupts.h"
#include "joypad.h"
#include "memory_map.h"
#include "ppu.h"
#include "serial.h"
#include "timer.h"

enum IODevice {
    IO_UNMAPPED,
    IO_JOYPAD,
    IO_SERIAL,
    IO_TIMER,
    IO_INTERRUPTS,
    IO_APU,
    IO_DMA,
    IO_PPU,
    IO_BOOT_ROM
};

static enum IODevice get_io_device(uint16_t address) {
    if (address == JOYP) {
        return IO_JOYPAD;
    }
    if (address >= SB && address <= SC) {
        return IO_SERIAL;
    }
    if (address >= DIV && address <= TAC) {
        return IO_TIMER;
    }
    if (address == INTERRUPT_FLAG_REGISTER) {
        return IO_INTERRUPTS;
    }
    if ((address >= AUD1SWEEP && address <= AUDENA) ||
        (address >= WAVE_RAM_START && address <= WAVE_RAM_END)) {
        return IO_APU;
    }
    // DMA sits inside the LCD register range.
    if (address == DMA) {
        return IO_DMA;
    }
    if (address >= LCDC && address <= WX) {
        return IO_PPU;
    }
    if (address == BANK) {
        return IO_BOOT_ROM;
    }
    return IO_UNMAPPED;
}

uint8_t io_read(uint16_t address) {
    switch (get_io_device(address)) {
        case IO_JOYPAD:
            return joypad_read(address);
        case IO_SERIAL:
            return serial_read(address);
        case IO_TIMER:
            return timer_read(address);
        case IO_INTERRUPTS:
            return get_IF();
        case IO_APU:
            return apu_read(address);
        case IO_DMA:
            return dma_read(address);
        case IO_PPU:
            return ppu_read(address);
        case IO_BOOT_ROM:
            return boot_rom_read(address);
        default:
            return 0xFF;
    }
}

void io_write(uint16_t address, uint8_t value) {
    switch (get_io_device(address)) {
        case IO_JOYPAD:
            joypad_write(address, value);
            break;
        case IO_SERIAL:
            serial_write(address, value);
            break;
        case IO_TIMER:
            timer_write(address, value);
            break;
        case IO_INTERRUPTS:
            write_IF(value);
            break;
        case IO_APU:
            apu_write(address, value);
            break;
        case IO_DMA:
            dma_write(address, value);
            break;
        case IO_PPU:
            ppu_write(address, value);
            break;
        case IO_BOOT_ROM:
            boot_rom_write(address, value);
            break;
        case IO_UNMAPPED:
            break;
    }
}
