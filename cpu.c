#include "cpu.h"
#include "bus.h"
#include <assert.h>

static struct CPU cpu;

#ifdef CPU_TEST
struct CPU cpu_get_state(void) {
    return cpu;
}

void cpu_set_state(struct CPU state) {
    cpu = state;
}
#endif


#define Z_FLAG_POS 7
#define Z_FLAG_MSK 1U << Z_FLAG_POS
#define N_FLAG_POS 6
#define N_FLAG_MSK 1U << N_FLAG_POS
#define H_FLAG_POS 5
#define H_FLAG_MSK 1U << H_FLAG_POS
#define C_FLAG_POS 4
#define C_FLAG_MSK 1U << C_FLAG_POS


#define BLOCK_0 0b00
#define BLOCK_1 0b01
#define BLOCK_2 0b10
#define BLOCK_3 0b11
#define HALT_OPCODE 0b01110110


static uint8_t fetch8(void) {
    return bus_read(cpu.PC++);
}

void cpu_init(uint8_t checksum) {
    cpu.A = 0x01;
    cpu.B = 0x00;
    cpu.C = 0x13;
    cpu.D = 0x00;
    cpu.E = 0xD8;
    cpu.H = 0x01;
    cpu.L = 0x4D;
    cpu.PC = 0x0100;
    cpu.SP = 0xFFFE;
    
    cpu.F = Z_FLAG_MSK;
    if (checksum) {
        cpu.F |= H_FLAG_MSK | C_FLAG_MSK;
    }
    
}

static void write_operand8(uint8_t code, uint8_t value) {
    assert(code < 8);
    switch(code){
        case 0:
            cpu.B = value;
            break;
        case 1:
            cpu.C = value;
            break;
        case 2:
            cpu.D = value;
            break;
        case 3:
            cpu.E = value;
            break;
        case 4:
            cpu.H = value;
            break;
        case 5:
            cpu.L = value;
            break;
        case 6:
            bus_write((uint16_t) cpu.H << 8 | cpu.L, value);
            break;
        case 7:
            cpu.A = value;
            break;
    }
}

static uint8_t read_operand8(uint8_t code) {
    assert(code < 8);
    switch(code){
        case 0:
            return cpu.B;
        case 1:
            return cpu.C;
        case 2:
            return cpu.D;
        case 3:
            return cpu.E;
        case 4:
            return cpu.H;
        case 5:
            return cpu.L;
        case 6:
            return bus_read((uint16_t) cpu.H << 8 | cpu.L);
        case 7:
            return cpu.A;

    }
}

static void arithmetic_8bit(uint8_t operator_code, uint8_t value) {
    assert(operator_code < 8);
    uint8_t result;
    uint8_t c_val;

    switch (operator_code){
        case 0:
        case 1:
            c_val = (operator_code == 1) ? ((cpu.F >> C_FLAG_POS) & 1u) : 0;
            result = cpu.A + value + c_val;
            cpu.F = 0;
            cpu.F |= ((cpu.A & 0xF) + (value & 0xF) + c_val > 0xF) << H_FLAG_POS;
            cpu.F |= (result < (cpu.A + c_val)) << C_FLAG_POS;
            break;
        case 2:
        case 3:
        case 7:
            c_val = (operator_code == 3) ? ((cpu.F >> C_FLAG_POS) & 1u) : 0;
            result = cpu.A - value - c_val;
            cpu.F = N_FLAG_MSK;
            cpu.F |= ((cpu.A & 0xF) - (value & 0xF) - c_val < 0) << H_FLAG_POS;
            cpu.F |= (cpu.A < (value + c_val)) << C_FLAG_POS;
            break;

        case 4:
            result = cpu.A & value;
            cpu.F = H_FLAG_MSK;
            break;
        case 5:
        case 6:
            result = (operator_code == 6) ? cpu.A | value : cpu.A ^ value;
            cpu.F = 0;
            break;

    }
    cpu.F |= (result == 0) << Z_FLAG_POS;
    if (operator_code != 7) { cpu.A = result; }
}

uint8_t execute(void) {
    uint8_t opcode = bus_read(cpu.PC);
    uint8_t lsb;
    uint8_t msb;
    uint8_t value;
    uint8_t dest_code;
    uint8_t source_code;
    uint8_t operator_code;
    uint8_t operand_code;

    cpu.PC+=1;
    switch(opcode >> 6) {
        case BLOCK_0:
            break;
        case BLOCK_1:
            if (opcode == HALT_OPCODE)
                break;
            source_code = opcode & 0b111;
            dest_code = (opcode >> 3) & 0b111;
            value = read_operand8(source_code);
            write_operand8(dest_code, value);
            if (source_code == 6 || dest_code == 6) {
                return 2;
            }
            return 1;
        case BLOCK_2:
            operator_code = (opcode >> 3) & 0b111;
            operand_code = opcode & 0b111;
            value = read_operand8(operand_code);
            arithmetic_8bit(operator_code, value);
            if (operand_code == 6) {
                return 2;
            }
            return 1;
        case BLOCK_3:
            if ((opcode & 0b111) == 0b110) {
                operator_code = (opcode >> 3) & 0b111;
                value = fetch8();
                arithmetic_8bit(operator_code, value);
                return 2;
            }
            break;
    }

    return 0;

}
