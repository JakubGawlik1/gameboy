#include "cpu.h"
#include "bus.h"
#include "interrupts.h"
#include "ppu.h"
#include "sync.h"
#include <assert.h>
#include <stdint.h>

#define DOTS_PER_M_CYCLE 4u

static struct CPU cpu;
static uint32_t cpu_dots;

uint32_t cpu_get_dots(void) {
    return cpu_dots;
}

static void cpu_internal_cycle(void) {
    cpu_dots += DOTS_PER_M_CYCLE;
}

static bool prepare_cpu_bus_access(uint16_t address) {
    if (requires_ppu_sync(address)) {
        ppu_sync(cpu_dots);
    }
    return cpu_can_access(address);
}

static uint8_t cpu_bus_read(uint16_t address) {
    uint8_t value = prepare_cpu_bus_access(address) ? bus_read(address) : 0xFF;
    cpu_dots += DOTS_PER_M_CYCLE;
    return value;
}

static void cpu_bus_write(uint16_t address, uint8_t value) {
    if (prepare_cpu_bus_access(address)) {
        bus_write(address, value);
    }
    cpu_dots += DOTS_PER_M_CYCLE;
}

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

#define R16STK_POS 4
#define R16STK_MSK 3U << R16STK_POS



#define BLOCK_0 0b00
#define BLOCK_1 0b01
#define BLOCK_2 0b10
#define BLOCK_3 0b11
#define HALT_OPCODE 0b01110110

// No wake signal until the joypad is connected.
#ifndef WAKE
#define WAKE false
#endif

static uint8_t fetch8(void) {
    return cpu_bus_read(cpu.PC++);
}

static uint16_t fetch16(void) {
    uint8_t lsb = cpu_bus_read(cpu.PC++);
    uint8_t msb = cpu_bus_read(cpu.PC++);

    return (uint16_t) msb << 8 | lsb;
}
static uint16_t pop16(void){
    uint8_t lsb = cpu_bus_read(cpu.SP++);
    uint8_t msb = cpu_bus_read(cpu.SP++);
    return (uint16_t) msb << 8 | lsb;
}
static void push16(uint16_t value){
    cpu_bus_write(--cpu.SP, value >> 8);
    cpu_bus_write(--cpu.SP, value & 0xFF);
}

static uint16_t getHL(void){
    return (uint16_t) cpu.H << 8 | cpu.L;
}

static bool check_condition(uint8_t cc) {
    assert(cc < 4);
    switch (cc) {
        case 0:
            return !(cpu.F & Z_FLAG_MSK);
        case 1:
            return (cpu.F & Z_FLAG_MSK);
        case 2:
            return !(cpu.F & C_FLAG_MSK);
        case 3:
            return (cpu.F & C_FLAG_MSK);
    }

}

static uint16_t read_r16_stk(uint8_t code) {
    assert(code < 4);
    switch (code){
        case 0:
            return (uint16_t) cpu.B << 8 | cpu.C;
        case 1:
            return (uint16_t) cpu.D << 8 | cpu.E;
        case 2:
            return getHL();
        case 3:
            return (uint16_t) cpu.A << 8 | cpu.F;
    }
}
static void write_r16_stk(uint8_t code, uint16_t value) {
    assert(code < 4);
    switch (code){
        case 0:
            cpu.B = value >> 8;
            cpu.C = value & 0xFF;
            break;
        case 1:
            cpu.D = value >> 8;
            cpu.E = value & 0xFF;
            break;
        case 2:
            cpu.H = value >> 8;
            cpu.L = value & 0xFF;
            break;
        case 3:
            cpu.A = value >> 8;
            cpu.F = value & 0xF0;
    }
}

// Block 0 uses SP where stack instructions use AF.
static uint16_t read_r16(uint8_t code) {
    return code == 3 ? cpu.SP : read_r16_stk(code);
}

static void write_r16(uint8_t code, uint16_t value) {
    if (code == 3) {
        cpu.SP = value;
    } else {
        write_r16_stk(code, value);
    }
}

void cpu_init(uint8_t checksum) {
    cpu_dots = 0;
    cpu.A = 0x01;
    cpu.B = 0x00;
    cpu.C = 0x13;
    cpu.D = 0x00;
    cpu.E = 0xD8;
    cpu.H = 0x01;
    cpu.L = 0x4D;
    cpu.PC = 0x0100;
    cpu.SP = 0xFFFE;
    cpu.IME = false;
    cpu.IME_next = false;
    cpu.state = CPU_RUNNING;
    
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
            cpu_bus_write(getHL(), value);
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
            return cpu_bus_read(getHL());
        case 7:
            return cpu.A;

    }
}

static uint8_t rotate_shift8(uint8_t operation, uint8_t value) {
    uint8_t temp;
    uint8_t c_val;
    switch (operation) {
        case 0: // RLC r8
            c_val = value >> 7;
            value = (value << 1) | c_val;
            break;
        case 1: // RRC r8
            c_val = value & 1u;
            value = (value >> 1) | (c_val << 7);
            break;
        case 2: // RL r8
            c_val = value >> 7;
            temp = (cpu.F >> C_FLAG_POS) & 1u;
            value = (value << 1) | temp;
            break;
        case 3: // RR r8
            c_val = value & 1u;
            temp = (cpu.F >> C_FLAG_POS) & 1u;
            value = (value >> 1) | (temp << 7);
            break;
        case 4: // SLA r8
            c_val = value >> 7;
            value = value << 1;
            break;
        case 5: // SRA r8
            temp = value >> 7;
            c_val = value & 1u;
            value = (value >> 1) | (temp << 7);
            break;
        case 6: // SWAP r8
            c_val = 0;
            temp = value & 0xF;
            value = (value >> 4) | (temp << 4);
            break;
        case 7: // SRL r8
            c_val = value & 1u;
            value = value >> 1;
            break;
        default:
            assert(0);
            return value;
    }
    cpu.F = c_val << C_FLAG_POS;
    cpu.F |= (value == 0) << Z_FLAG_POS;
    return value;
}

static uint8_t execute_cb(uint8_t opcode) {
    uint8_t operand_code = opcode & 0b111;
    uint8_t pos = (opcode >> 3) & 0b111;
    uint8_t value = read_operand8(operand_code);

    if ((opcode & 0xC0) == 0) {
        value = rotate_shift8(pos, value);
        write_operand8(operand_code, value);
        return operand_code == 6 ? 4 : 2;
    }
    if ((opcode & 0xC0) == 0x40) { // BIT b, r8
        cpu.F = (cpu.F & C_FLAG_MSK) | H_FLAG_MSK;
        cpu.F |= ((value & (1u << pos)) == 0) << Z_FLAG_POS;
        if (operand_code == 6) { return 3; }
        return 2;

    }
    if ((opcode & 0xC0) == 0x80) { // RES b, r8
        value &= ~(1u << pos);
        write_operand8(operand_code, value);
        if (operand_code == 6) { return 4; }
        return 2;

    }
    value |= (1u << pos); // SET b, r8
    write_operand8(operand_code, value);
    if (operand_code == 6) { return 4; }
    return 2;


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

static uint8_t execute_block0(uint8_t opcode) {
    uint8_t r8 = (opcode >> 3) & 7;
    uint8_t r16 = opcode >> 4;

    switch (opcode & 7) {
        case 4: // INC r8
        case 5: { // DEC r8
            bool decrement = (opcode & 1) != 0;
            uint8_t value = read_operand8(r8);
            uint8_t result = decrement ? value - 1 : value + 1;
            cpu.F &= C_FLAG_MSK;
            if (decrement) cpu.F |= N_FLAG_MSK;
            if ((value & 0x0F) == (decrement ? 0 : 0x0F)) cpu.F |= H_FLAG_MSK;
            if (result == 0) cpu.F |= Z_FLAG_MSK;
            write_operand8(r8, result);
            return r8 == 6 ? 3 : 1;
        }
        case 6: // LD r8, n8
            write_operand8(r8, fetch8());
            return r8 == 6 ? 3 : 2;
    }

    switch (opcode & 0x0F) {
        case 0x01: // LD r16, n16
            write_r16(r16, fetch16());
            return 3;
        case 0x02: // LD (BC/DE/HL+/HL-), A
        case 0x0A: { // LD A, (BC/DE/HL+/HL-)
            uint16_t address = r16 < 2 ? read_r16(r16) : getHL();
            if (opcode & 0x08) {
                cpu.A = cpu_bus_read(address);
            } else {
                cpu_bus_write(address, cpu.A);
            }
            if (r16 == 2) write_r16(2, address + 1);
            if (r16 == 3) write_r16(2, address - 1);
            return 2;
        }
        case 0x03: // INC r16
            cpu_internal_cycle();
            write_r16(r16, read_r16(r16) + 1);
            return 2;
        case 0x0B: // DEC r16
            cpu_internal_cycle();
            write_r16(r16, read_r16(r16) - 1);
            return 2;
        case 0x09: { // ADD HL, r16
            cpu_internal_cycle();
            uint16_t hl = getHL();
            uint16_t value = read_r16(r16);
            uint32_t sum = (uint32_t)hl + value;
            cpu.F &= Z_FLAG_MSK;
            if ((hl & 0xFFF) + (value & 0xFFF) > 0xFFF) cpu.F |= H_FLAG_MSK;
            if (sum > 0xFFFF) cpu.F |= C_FLAG_MSK;
            write_r16(2, (uint16_t)sum);
            return 2;
        }
    }

    switch (opcode) {
        case 0x00: // NOP
            return 1;
        case 0x08: { // LD (a16), SP
            uint16_t address = fetch16();
            cpu_bus_write(address, cpu.SP & 0xFF);
            cpu_bus_write((uint16_t)(address + 1), cpu.SP >> 8);
            return 5;
        }
        case 0x10: // STOP
            cpu.PC++; // Skip the padding byte without charging a second M-cycle.
            cpu.state = CPU_STOPPED;
            return 1;
        case 0x18: // JR e8
        case 0x20: // JR NZ, e8
        case 0x28: // JR Z, e8
        case 0x30: // JR NC, e8
        case 0x38: { // JR C, e8
            int8_t offset = (int8_t)fetch8();
            if (opcode != 0x18 && !check_condition((opcode >> 3) & 3)) {
                return 2;
            }
            cpu_internal_cycle();
            cpu.PC += offset;
            return 3;
        }
        case 0x07: // RLCA
        case 0x0F: // RRCA
        case 0x17: // RLA
        case 0x1F: // RRA
            cpu.A = rotate_shift8(opcode >> 3, cpu.A);
            cpu.F &= C_FLAG_MSK; // Unlike CB rotations, these always clear Z.
            return 1;
        case 0x27:; // DAA
            uint8_t correction = 0;
            if (cpu.F & N_FLAG_MSK) {
                if (cpu.F & H_FLAG_MSK) {
                    correction += 0x06;
                }
                if (cpu.F & C_FLAG_MSK) {
                    correction += 0x60;
                }
                cpu.A -= correction;
            }
            else {
                if (cpu.F & H_FLAG_MSK || (cpu.A & 0x0F) > 0x9) {
                    correction += 0x06;
                }
                if (cpu.F & C_FLAG_MSK || cpu.A > 0x99) {
                    correction += 0x60;
                    cpu.F |= C_FLAG_MSK;
                }
                cpu.A += correction;
            }
            cpu.F &= ~(H_FLAG_MSK | Z_FLAG_MSK);
            if (cpu.A == 0) {
                cpu.F |= Z_FLAG_MSK;
            }
            return 1;
        case 0x2F: // CPL
            cpu.A = ~cpu.A;
            cpu.F |= N_FLAG_MSK | H_FLAG_MSK;
            return 1;
        case 0x37: // SCF
            cpu.F = (cpu.F & Z_FLAG_MSK) | C_FLAG_MSK;
            return 1;
        case 0x3F: // CCF
            cpu.F &= Z_FLAG_MSK | C_FLAG_MSK;
            cpu.F ^= C_FLAG_MSK;
            return 1;
    }
    return 0;
}

static uint8_t execute_block3(uint8_t opcode) {
    int8_t e;
    uint16_t nn;

    if ((opcode & 0b111) == 0b110) {
        uint8_t operator_code = (opcode >> 3) & 0b111;
        uint8_t value = fetch8();
        arithmetic_8bit(operator_code, value);
        return 2;
    }

    uint8_t cc = (opcode >> 3) & 0b11;
    switch (opcode & 0b11100111) {
        case 0b11000000: // RET cc
            cpu_internal_cycle();
            if (!check_condition(cc)) {return 2;}
            cpu.PC = pop16();
            cpu_internal_cycle();
            return 5;
        case 0b11000010: // JP cc, nn
            nn = fetch16();
            if (!check_condition(cc)) {return 3;}
            cpu_internal_cycle();
            cpu.PC = nn;
            return 4;
        case 0b11000100: // CALL cc, nn
            nn = fetch16();
            if (!check_condition(cc)) {return 3;}
            cpu_internal_cycle();
            push16(cpu.PC);
            cpu.PC = nn;
            return 6;
    }

    uint8_t reg_code = (opcode & R16STK_MSK) >> R16STK_POS;
    switch (opcode & 0b11001111) {
        case 0b11000001:
            write_r16_stk(reg_code, pop16());
            return 3;
        case 0b11000101:
            nn = read_r16_stk(reg_code);
            cpu_internal_cycle();
            push16(nn);
            return 4;
    }

    if ((opcode & 0b11000111) == 0b11000111) {
        cpu_internal_cycle();
        push16(cpu.PC);
        cpu.PC = opcode & 0b00111000;
        return 4;
    }

    switch (opcode) {
        case 0xC3: // JP nn
            cpu.PC = fetch16();
            cpu_internal_cycle();
            return 4;

        case 0xC9: // RET
            cpu.PC = pop16();
            cpu_internal_cycle();
            return 4;

        case 0xCB: // PREFIX CB
            return execute_cb(fetch8());

        case 0xCD: // CALL nn
            nn = fetch16();
            cpu_internal_cycle();
            push16(cpu.PC);
            cpu.PC = nn;
            return 6;

        case 0xD9: // RETI
            cpu.PC = pop16();
            cpu_internal_cycle();
            cpu.IME = 1;
            return 4;

        case 0xE0: // LDH (a8), A
            nn = 0xFF00 | fetch8();
            cpu_bus_write(nn, cpu.A);
            return 3;

        case 0xE2: // LDH (C), A
            nn = 0xFF00 | cpu.C;
            cpu_bus_write(nn, cpu.A);
            return 2;

        case 0xF8: // LD HL, SP+e8
        case 0xE8: // ADD SP, e8
            e = fetch8();
            cpu_internal_cycle();
            nn = cpu.SP + e;
            cpu.F = 0;
            cpu.F |= ((cpu.SP & 0x0F) + ((uint8_t) e & 0xF) > 0x0F) << H_FLAG_POS;
            cpu.F |= ((cpu.SP & 0xFF) + (uint8_t) e > 0xFF) << C_FLAG_POS;
            if (opcode == 0xF8) {
                cpu.H = nn >> 8;
                cpu.L = nn & 0xFF;
                return 3;
            }
            cpu_internal_cycle();
            cpu.SP = nn;
            return 4;

        case 0xE9: // JP HL
            cpu.PC = getHL();
            return 1;

        case 0xEA: // LD (a16), A
            nn = fetch16();
            cpu_bus_write(nn, cpu.A);
            return 4;

        case 0xF0: // LDH A, (a8)
            nn = 0xFF00 | fetch8();
            cpu.A = cpu_bus_read(nn);
            return 3;

        case 0xF2: // LDH A, (C)
            nn = 0xFF00 | cpu.C;
            cpu.A = cpu_bus_read(nn);
            return 2;

        case 0xF3: // DI
            cpu.IME = 0;
            cpu.IME_next = 0;
            return 1;

        case 0xF9: // LD SP, HL
            cpu_internal_cycle();
            cpu.SP = getHL();
            return 2;

        case 0xFA: // LD A, (a16)
            nn = fetch16();
            cpu.A = cpu_bus_read(nn);
            return 4;

        case 0xFB: // EI
            if (cpu.IME_next == 0) {cpu.IME_next = 2;}
            return 1;
        case 0xD3:
        case 0xDB:
        case 0xDD:
        case 0xE3:
        case 0xE4:
        case 0xEB:
        case 0xEC:
        case 0xED:
        case 0xF4:
        case 0xFC:
        case 0xFD:
            while (1);
    }
    return 0;
}

uint8_t execute(void) {
    if (cpu.state == CPU_STOPPED) {
        if (!WAKE) {return 0;}
        cpu_internal_cycle();
        cpu.state = CPU_RUNNING;
        return 1;
    }

    switch (cpu.IME_next) {
        case 2:
            cpu.IME_next--;
            break;
        case 1:
            cpu.IME = 1;
            cpu.IME_next = 0;
    }

    uint8_t pending_mask = interrupts_pending();
    if (cpu.state == CPU_HALTED) {
        if (!pending_mask) {
            cpu_internal_cycle();
            return 1;
        }
        cpu.state = CPU_RUNNING;
    }
    if (cpu.IME && pending_mask) {
        // Two wait cycles before the stack writes.
        cpu_internal_cycle();
        cpu_internal_cycle();
        if (cpu.state == CPU_HALT_BUG) {
            cpu.PC--;
            cpu.state = CPU_RUNNING;
        }
        push16(cpu.PC);
        cpu_internal_cycle();
        if (pending_mask & INT_VBLANK) {
            cpu.PC = INT_VBLANK_VECTOR;
            clear_IF_flag(INT_VBLANK);
        }
        else if (pending_mask & INT_LCD) {
            cpu.PC = INT_LCD_VECTOR;
            clear_IF_flag(INT_LCD);
        }
        else if (pending_mask & INT_TIMER) {
            cpu.PC = INT_TIMER_VECTOR;
            clear_IF_flag(INT_TIMER);
        }
        else if (pending_mask & INT_SERIAL) {
            cpu.PC = INT_SERIAL_VECTOR;
            clear_IF_flag(INT_SERIAL);
        }
        else if (pending_mask & INT_JOYPAD) {
            cpu.PC = INT_JOYPAD_VECTOR;
            clear_IF_flag(INT_JOYPAD);
        }
        cpu.IME = 0;
        return 5;
    }

    uint8_t opcode = cpu_bus_read(cpu.PC);

    if (cpu.state == CPU_HALT_BUG) {
        cpu.state = CPU_RUNNING;
    }
    else {
        cpu.PC+=1;
    }


    uint8_t value;
    uint8_t dest_code;
    uint8_t source_code;
    uint8_t operator_code;
    uint8_t operand_code;

    switch(opcode >> 6) {
        case BLOCK_0:
            return execute_block0(opcode);
        case BLOCK_1:
            if (opcode == HALT_OPCODE){
                if (cpu.IME == 0 && cpu.state == CPU_RUNNING && interrupts_pending()) {
                    cpu.state = CPU_HALT_BUG;
                }
                else {
                    cpu.state = CPU_HALTED;
                }
                return 1;
            }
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
            return execute_block3(opcode);
    }

    return 0;
}
