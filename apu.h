#pragma once
#include <stdint.h>

// Channel 1
#define AUD1SWEEP 0xFF10  // NR10
#define AUD1LEN   0xFF11  // NR11
#define AUD1ENV   0xFF12  // NR12
#define AUD1LOW   0xFF13  // NR13
#define AUD1HIGH  0xFF14  // NR14

// Channel 2
#define AUD2LEN   0xFF16  // NR21
#define AUD2ENV   0xFF17  // NR22
#define AUD2LOW   0xFF18  // NR23
#define AUD2HIGH  0xFF19  // NR24

// Channel 3
#define AUD3ENA   0xFF1A  // NR30
#define AUD3LEN   0xFF1B  // NR31
#define AUD3LEVEL 0xFF1C  // NR32
#define AUD3LOW   0xFF1D  // NR33
#define AUD3HIGH  0xFF1E  // NR34

// Channel 4
#define AUD4LEN   0xFF20  // NR41
#define AUD4ENV   0xFF21  // NR42
#define AUD4POLY  0xFF22  // NR43
#define AUD4GO    0xFF23  // NR44

// Master controls
#define AUDVOL    0xFF24  // NR50
#define AUDTERM   0xFF25  // NR51
#define AUDENA    0xFF26  // NR52

// Channel 3 wave pattern RAM
#define WAVE_RAM_START 0xFF30
#define WAVE_RAM_END   0xFF3F

uint8_t apu_read(uint16_t address);
void apu_write(uint16_t address, uint8_t value);
