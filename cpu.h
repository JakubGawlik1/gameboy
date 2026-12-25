#pragma once
#include <stdbool.h>
#include <stdint.h>

struct CPU {
    uint8_t A, B, C, D, E, F, H, L;
    uint16_t PC, SP;
};

extern struct CPU cpu;

uint8_t execute();
void cpu_init(uint8_t checksum);
