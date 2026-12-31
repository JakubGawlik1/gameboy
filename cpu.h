#pragma once
#include <stdbool.h>
#include <stdint.h>

enum CPUState {
    CPU_RUNNING,
    CPU_HALTED,
    CPU_HALT_BUG,
    CPU_STOPPED
};

struct CPU {
    uint8_t A, B, C, D, E, F, H, L;
    uint16_t PC, SP;
    bool IME;
    uint8_t IME_next;
    enum CPUState state;
};


uint8_t execute(void);
void cpu_init(uint8_t checksum);
uint32_t cpu_get_dots(void);

#ifdef CPU_TEST
struct CPU cpu_get_state(void);
void cpu_set_state(struct CPU state);
#endif
