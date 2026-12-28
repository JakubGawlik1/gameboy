#include "bus.h"
#include "cpu.h"

#include <stdio.h>
#include <stdlib.h>

static uint8_t memory[65536];
static uint8_t opcode;

uint8_t bus_read(uint16_t address) {
    return memory[address];
}

void bus_write(uint16_t address, uint8_t value) {
    memory[address] = value;
}

static void expect(const char *field, unsigned actual, unsigned expected) {
    if (actual != expected) {
        fprintf(stderr, "0x%02X %s: expected 0x%X, got 0x%X\n",
                opcode, field, expected, actual);
        exit(EXIT_FAILURE);
    }
}

static struct CPU step(struct CPU initial, uint8_t op, uint16_t immediate, unsigned cycles) {
    opcode = op;
    memory[initial.PC] = op;
    memory[(uint16_t)(initial.PC + 1)] = immediate & 0xFF;
    memory[(uint16_t)(initial.PC + 2)] = immediate >> 8;
    cpu_set_state(initial);
    expect("M-cycles", execute(), cycles);
    return cpu_get_state();
}

static void test_bytes(void) {
    for (unsigned i = 0; i < 8; i++) {
        struct CPU s = {.PC = 0x150, .H = 0xC0, .L = 0x42, .F = 0xF0};
        uint8_t *regs[] = {&s.B, &s.C, &s.D, &s.E, &s.H, &s.L, &memory[0xC042], &s.A};
        s = step(s, 0x06 + 8*i, 0xFF, i == 6 ? 3 : 2); // LD r8, n8
        expect("operand", *regs[i], 0xFF);
        expect("F", s.F, 0xF0);
        s = step(s, 0x04 + 8*i, 0, i == 6 ? 3 : 1); // INC r8
        expect("operand", *regs[i], 0);
        expect("F", s.F, 0xB0);
        s = step(s, 0x05 + 8*i, 0, i == 6 ? 3 : 1); // DEC r8
        expect("operand", *regs[i], 0xFF);
        expect("F", s.F, 0x70);
        expect("PC", s.PC, 0x154);
    }
}

static uint16_t pair(struct CPU s, unsigned index) {
    uint16_t values[] = {s.B*256 + s.C, s.D*256 + s.E, s.H*256 + s.L, s.SP};
    return values[index];
}

static void test_words(void) {
    for (unsigned i = 0; i < 4; i++) {
        struct CPU s = {.PC = 0x150, .H = 0x0F, .L = 0xFF, .F = 0xC0};
        s = step(s, 0x01 + 16*i, 0xFFFF, 3); // LD r16, n16
        expect("pair", pair(s, i), 0xFFFF);
        s = step(s, 0x03 + 16*i, 0, 2); // INC r16
        expect("pair", pair(s, i), 0);
        s = step(s, 0x0B + 16*i, 0, 2); // DEC r16
        expect("pair", pair(s, i), 0xFFFF);
        expect("F", s.F, 0xC0);
        s = step(s, 0x09 + 16*i, 0, 2); // ADD HL, r16
        expect("HL", pair(s, 2), i == 2 ? 0xFFFE : 0x0FFE);
        expect("F", s.F, 0xB0);
        expect("PC", s.PC, 0x156);
    }
    struct CPU s = {.PC = 0x150, .SP = 0xCAFE};
    s = step(s, 0x08, 0xFFFF, 5); // LD (a16), SP
    expect("low byte", memory[0xFFFF], 0xFE);
    expect("high byte", memory[0], 0xCA);
    expect("PC", s.PC, 0x153);
}

static void test_indirect(void) {
    const uint16_t addresses[] = {0x1234, 0x5678, 0xC0FF, 0xC0FF};
    const uint16_t expected_hl[] = {0xC0FF, 0xC0FF, 0xC100, 0xC0FE};
    for (unsigned i = 0; i < 4; i++) {
        struct CPU s = {.PC = 0x150, .A = 0xA5, .B = 0x12, .C = 0x34,
                        .D = 0x56, .E = 0x78, .H = 0xC0, .L = 0xFF};
        memory[addresses[i]] = 0x5A;
        struct CPU load = step(s, 0x0A + 16*i, 0, 2);
        expect("A", load.A, 0x5A);
        expect("HL", pair(load, 2), expected_hl[i]);
        struct CPU store = step(s, 0x02 + 16*i, 0, 2);
        expect("memory", memory[addresses[i]], 0xA5);
        expect("HL", pair(store, 2), expected_hl[i]);
    }
}

static void test_jumps(void) {
    struct CPU s = {.PC = 0xFFFF};
    expect("PC", step(s, 0x00, 0, 1).PC, 0); // NOP
    expect("PC", step(s, 0x18, 0xFE, 3).PC, 0xFFFF); // JR -2
    const uint8_t taken[] = {0, 0x80, 0, 0x10};
    for (unsigned i = 0; i < 4; i++) {
        s.F = taken[i];
        expect("PC", step(s, 0x20 + 8*i, 0x7F, 3).PC, 0x80);
        s.F ^= 0x90;
        expect("PC", step(s, 0x20 + 8*i, 0x7F, 2).PC, 1);
    }
}

static void test_accumulator(void) {
    const struct { uint8_t op, a, f, result, flags; } cases[] = {
        {0x07, 0x80, 0xE0, 0x01, 0x10}, // RLCA
        {0x0F, 0x01, 0xE0, 0x80, 0x10}, // RRCA
        {0x17, 0x80, 0xE0, 0x00, 0x10}, // RLA
        {0x1F, 0x00, 0xF0, 0x80, 0x00}, // RRA
        {0x2F, 0xA5, 0x90, 0x5A, 0xF0}, // CPL
        {0x37, 0xA5, 0xE0, 0xA5, 0x90}, // SCF
        {0x3F, 0xA5, 0xF0, 0xA5, 0x80}, // CCF
        {0x3F, 0xA5, 0x00, 0xA5, 0x10},
        {0xCB, 0x80, 0x00, 0x00, 0x90}, // RL A sets Z, unlike RLA
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        struct CPU s = {.PC = 0x150, .A = cases[i].a, .F = cases[i].f};
        s = step(s, cases[i].op, 0x17, cases[i].op == 0xCB ? 2 : 1);
        expect("A", s.A, cases[i].result);
        expect("F", s.F, cases[i].flags);
    }
}

int main(void) {
    test_bytes();
    test_words();
    test_indirect();
    test_jumps();
    test_accumulator();
    return EXIT_SUCCESS;
}
