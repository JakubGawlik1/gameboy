#include "bus.h"
#include "cpu.h"

#include <stdio.h>
#include <stdlib.h>

// Block 2 only fetches the opcode and, for (HL), one operand.
static uint8_t memory[65536];
static uint16_t read_addresses[2];
static unsigned reads, writes;

uint8_t bus_read(uint16_t address) {
    if (reads < 2) {
        read_addresses[reads] = address;
    }
    reads++;
    return memory[address];
}

void bus_write(uint16_t address, uint8_t value) {
    writes++;
    memory[address] = value;
}

enum { Z = 0x80, N = 0x40, H = 0x20, C = 0x10 };

// SM83 instruction set, section 7.4 of Gekkio's technical reference.
// Keep the full result until both overflow and underflow have been checked.
static struct CPU expected_cpu(struct CPU initial, uint8_t opcode, uint8_t operand) {
    struct CPU expected = initial;
    int carry = (initial.F & C) != 0;
    int a = initial.A;
    int result;
    uint8_t group = opcode & 0xF8;

    switch (group) {
        case 0x80: result = a + operand;         break; // ADD
        case 0x88: result = a + operand + carry; break; // ADC
        case 0x90: result = a - operand;         break; // SUB
        case 0x98: result = a - operand - carry; break; // SBC
        case 0xA0: result = a & operand;         break; // AND
        case 0xA8: result = a ^ operand;         break; // XOR
        case 0xB0: result = a | operand;         break; // OR
        case 0xB8: result = a - operand;         break; // CP
        default: abort();
    }

    uint8_t byte = (uint8_t)result;
    expected.F = byte == 0 ? Z : 0;
    if (group == 0xA0) {
        expected.F |= H;
    } else if (group <= 0x98 || group == 0xB8) {
        if (group == 0x90 || group == 0x98 || group == 0xB8) {
            expected.F |= N;
        }
        // XOR removes the two input bits, leaving the carry/borrow into bit 4.
        if ((a ^ operand ^ byte) & 0x10) {
            expected.F |= H;
        }
        if (result < 0 || result > 255) {
            expected.F |= C;
        }
    }
    if (group != 0xB8) {
        expected.A = byte;
    }
    expected.PC++;
    return expected;
}

static int failures;

static void expect(const char *field, unsigned actual, unsigned expected) {
    if (actual != expected) {
        fprintf(stderr, "%s: expected 0x%X, got 0x%X\n", field, expected, actual);
        failures++;
    }
}

static void test_alu(uint8_t opcode, uint8_t a, uint8_t operand, uint8_t flags) {
    struct CPU initial = {
        .A = a, .F = flags, .B = 0x12, .C = 0x34, .D = 0x56, .E = 0x78,
        .H = 0xC3, .L = 0x5A, .PC = 0x20FF, .SP = 0xDF10
    };
    unsigned source = opcode & 7;
    uint8_t at_hl = 0x69;
    uint8_t *sources[] = {
        &initial.B, &initial.C, &initial.D, &initial.E,
        &initial.H, &initial.L, &at_hl, &initial.A
    };
    *sources[source] = operand;
    uint16_t hl = (uint16_t)(initial.H * 256 + initial.L);
    memory[hl] = at_hl;
    memory[initial.PC] = opcode;
    reads = writes = 0;
    cpu_set_state(initial);

    uint8_t cycles = execute();
    struct CPU actual = cpu_get_state();
    struct CPU expected = expected_cpu(initial, opcode, operand);
    expect("A", actual.A, expected.A);
    expect("F", actual.F, expected.F);
    expect("PC", actual.PC, expected.PC);
    expect("SP", actual.SP, expected.SP);
    expect("B", actual.B, expected.B);
    expect("C", actual.C, expected.C);
    expect("D", actual.D, expected.D);
    expect("E", actual.E, expected.E);
    expect("H", actual.H, expected.H);
    expect("L", actual.L, expected.L);
    expect("M-cycles", cycles, source == 6 ? 2 : 1);
    expect("reads", reads, source == 6 ? 2 : 1);
    expect("opcode address", read_addresses[0], initial.PC);
    if (source == 6) {
        expect("operand address", read_addresses[1], hl);
    }
    expect("writes", writes, 0);
    if (failures) {
        fprintf(stderr, "opcode=0x%02X A=0x%02X operand=0x%02X F=0x%02X\n",
                opcode, a, operand, flags);
        exit(EXIT_FAILURE);
    }
}

int main(int argc, char **argv) {
    if (argc != 2) {
        return EXIT_FAILURE;
    }
    char *end;
    unsigned long parsed = strtoul(argv[1], &end, 0);
    if (*end || parsed < 0x80 || parsed > 0xBF) {
        return EXIT_FAILURE;
    }

    cpu_init(0);
    const uint8_t opcode = (uint8_t)parsed;
    // Toggle carry independently of the other incoming flags.
    const uint8_t flags[] = {0, C, Z | N | H, Z | N | H | C};
    for (size_t i = 0; i < sizeof flags / sizeof flags[0]; i++) {
        for (int a = 0; a <= 255; a++) {
            if ((opcode & 7) == 7) {
                test_alu(opcode, (uint8_t)a, (uint8_t)a, flags[i]);
            } else {
                for (int operand = 0; operand <= 255; operand++) {
                    test_alu(opcode, (uint8_t)a, (uint8_t)operand, flags[i]);
                }
            }
        }
    }
    return EXIT_SUCCESS;
}
