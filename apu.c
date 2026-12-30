#include "apu.h"
#include <stdbool.h>

static uint8_t registers[AUDENA - AUD1SWEEP + 1u];
static uint8_t wave_ram[WAVE_RAM_END - WAVE_RAM_START + 1u];

static bool is_audio_register(uint16_t address) {
    return (address >= AUD1SWEEP && address <= AUD1HIGH) ||
           (address >= AUD2LEN && address <= AUD3HIGH) ||
           (address >= AUD4LEN && address <= AUDENA);
}

uint8_t apu_read(uint16_t address) {
    if (is_audio_register(address)) {
        return registers[address - AUD1SWEEP];
    }
    if (address >= WAVE_RAM_START && address <= WAVE_RAM_END) {
        return wave_ram[address - WAVE_RAM_START];
    }
    return 0xFF;
}

void apu_write(uint16_t address, uint8_t value) {
    if (is_audio_register(address)) {
        registers[address - AUD1SWEEP] = value;
    } else if (address >= WAVE_RAM_START && address <= WAVE_RAM_END) {
        wave_ram[address - WAVE_RAM_START] = value;
    }
}
