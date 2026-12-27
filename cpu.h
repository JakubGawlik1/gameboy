#pragma once
#include <stdbool.h>
#include <stdint.h>

struct CPU {
    uint8_t A, B, C, D, E, F, H, L;
    uint16_t PC, SP;
    bool IME, IME_next;
};

uint8_t execute(void);
void cpu_init(uint8_t checksum);

#ifdef CPU_TEST
struct CPU cpu_get_state(void);
void cpu_set_state(struct CPU state);
#endif
