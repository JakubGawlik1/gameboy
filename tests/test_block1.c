#include "bus.h"
#include "cpu.h"

#include <stdio.h>
#include <stdlib.h>

// Flat test bus. Each CTest case runs in its own process.
static uint8_t memory[65536];
static unsigned reads, writes;
static uint16_t last_read, last_write;

uint8_t bus_read(uint16_t address) {
    reads++;
    last_read = address;
    return memory[address];
}

void bus_write(uint16_t address, uint8_t value) {
    writes++;
    last_write = address;
    memory[address] = value;
}

static int failures;

static void expect(const char *field, unsigned actual, unsigned expected) {
    if (actual != expected) {
        fprintf(stderr, "%s: expected 0x%X, got 0x%X\n", field, expected, actual);
        failures++;
    }
}

static void check_cpu(struct CPU expected) {
    const struct CPU actual = cpu_get_state();
    expect("PC", actual.PC, expected.PC);
    expect("SP", actual.SP, expected.SP);
    expect("A", actual.A, expected.A);
    expect("F", actual.F, expected.F);
    expect("B", actual.B, expected.B);
    expect("C", actual.C, expected.C);
    expect("D", actual.D, expected.D);
    expect("E", actual.E, expected.E);
    expect("H", actual.H, expected.H);
    expect("L", actual.L, expected.L);
}

static void test_ld(uint8_t opcode, struct CPU initial, uint8_t at_hl) {
    cpu_init(0);
    cpu_set_state(initial);
    const uint16_t hl = (uint16_t)(initial.H * 256 + initial.L);
    memory[initial.PC] = opcode;
    memory[hl] = at_hl;
    reads = writes = 0;

    // SM83 LD table: rows select the destination, columns select the source.
    struct CPU expected = initial;
    uint8_t *operands[] = {
        &expected.B, &expected.C, &expected.D, &expected.E,
        &expected.H, &expected.L, &at_hl, &expected.A
    };
    unsigned row = (opcode - 0x40) / 8;
    unsigned column = (opcode - 0x40) % 8;
    *operands[row] = *operands[column];
    expected.PC++;

    uint8_t cycles = execute();
    check_cpu(expected);
    expect("M-cycles", cycles, row == 6 || column == 6 ? 2 : 1);
    expect("reads", reads, column == 6 ? 2 : 1);
    expect("last read address", last_read, column == 6 ? hl : initial.PC);
    expect("writes", writes, row == 6 ? 1 : 0);
    if (row == 6) {
        expect("write address", last_write, hl);
    }
    expect("memory at original HL", memory[hl], at_hl);
}

static void test_halt(void) {
    cpu_init(0);
    struct CPU expected = cpu_get_state();
    memory[expected.PC] = 0x76;
    memory[expected.PC + 1] = 0x47; // LD B, A must not execute while halted.
    memory[0xFFFF] = 0; // IE
    memory[0xFF0F] = 0; // IF
    expected.PC++;

    expect("HALT entry M-cycles", execute(), 1);
    check_cpu(expected);
    execute();
    check_cpu(expected);
    expect("writes", writes, 0);
}

int main(int argc, char **argv) {
    if (argc != 2) {
        return EXIT_FAILURE;
    }
    char *end;
    unsigned long opcode = strtoul(argv[1], &end, 0);
    if (*end || opcode < 0x40 || opcode > 0x7F) {
        return EXIT_FAILURE;
    }
    if (opcode == 0x76) {
        test_halt();
    } else {
        test_ld((uint8_t)opcode, (struct CPU){
            .A = 0xFE, .F = 0x00, .B = 0x00, .C = 0xFF, .D = 0x80,
            .E = 0x17, .H = 0xC3, .L = 0x5A, .PC = 0x20FF, .SP = 0xDF10
        }, 0x69);
        test_ld((uint8_t)opcode, (struct CPU){
            .A = 0x11, .F = 0xF0, .B = 0x7F, .C = 0x01, .D = 0x22,
            .E = 0x83, .H = 0xD4, .L = 0xA5, .PC = 0x1234, .SP = 0xFFFE
        }, 0x00);
    }
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
