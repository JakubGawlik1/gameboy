#include "bus.h"
#include "cpu.h"
#include "interrupts.h"
#include "ppu.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t memory[65536];
static uint32_t start_dot;
static char trace[7];

static void record_access(char operation) {
    uint32_t dots = cpu_get_dots() - start_dot;
    if (dots % 4 != 0 || dots / 4 >= sizeof trace - 1 || trace[dots / 4] != '-') {
        fprintf(stderr, "Unexpected bus access at dot %u\n", (unsigned)dots);
        exit(EXIT_FAILURE);
    }
    trace[dots / 4] = operation;
}

uint8_t bus_read(uint16_t address) {
    record_access('R');
    return memory[address];
}

void bus_write(uint16_t address, uint8_t value) {
    record_access('W');
    memory[address] = value;
}

// Each character is one M-cycle. A dash means no bus access.
static void step(const char *expected) {
    start_dot = cpu_get_dots();
    if (strlen(expected) >= sizeof trace) exit(EXIT_FAILURE);
    memset(trace, 0, sizeof trace);
    memset(trace, '-', strlen(expected));
    uint8_t cycles = execute();
    uint32_t dots = cpu_get_dots() - start_dot;
    if (cycles != strlen(expected) || dots != 4u * cycles || strcmp(trace, expected)) {
        fprintf(stderr, "Expected '%s', got '%s', %u M-cycles and %u dots\n",
                expected, trace, cycles, (unsigned)dots);
        exit(EXIT_FAILURE);
    }
}

static void test_video_access(void) {
    cpu_init(0);
    struct CPU state = cpu_get_state();
    state.H = 0x80;
    state.L = 0;
    cpu_set_state(state);
    memory[0x8000] = 0x42;
    memory[0x100] = 0x7E; // LD A, (HL)
    memory[0x101] = 0x77; // LD (HL), A
    memory[0x102] = 0x7E;

    ppu_write(STAT, PPU_DRAWING);
    step("R-");
    if (cpu_get_state().A != 0xFF) exit(EXIT_FAILURE);
    step("R-");
    if (memory[0x8000] != 0x42) exit(EXIT_FAILURE);

    ppu_write(STAT, PPU_HBLANK);
    step("RR");
    if (cpu_get_state().A != 0x42) exit(EXIT_FAILURE);
}

int main(void) {
    test_video_access();
    cpu_init(0);
    memory[0x100] = 0xCD; // CALL $0200
    memory[0x101] = 0x00;
    memory[0x102] = 0x02;
    memory[0x200] = 0xC0; // RET NZ, not taken
    memory[0x201] = 0xC8; // RET Z, taken
    memory[0x103] = 0xFB; // EI
    memory[0x104] = 0x34; // INC (HL)
    memory[0x105] = 0x76; // HALT
    step("RRR-WW");
    step("R-");
    step("R-RR-");
    step("R");
    step("RRW");
    step("R");
    step("-");

    write_IE(INT_TIMER);
    write_IF(INT_TIMER);
    step("--WW-");

    cpu_init(0);
    if (cpu_get_dots() != 0) return EXIT_FAILURE;
    memory[0x100] = 0x10; // STOP
    step("R");
    step("");
    return EXIT_SUCCESS;
}
