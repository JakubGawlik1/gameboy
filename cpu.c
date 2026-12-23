#include "cpu.h"
#include "bus.h"


struct CPU {
    uint8_t A, B, C, D, E, F, H, L;
    uint16_t PC, SP;
};

struct CPU cpu;

#define Z_FLAG_MSK 1U << 7
#define N_FLAG_MSK 1U << 6
#define H_FLAG_MSK 1U << 5
#define C_FLAG_MSK 1U << 4

#define Z_FLAG() (cpu.F & Z_FLAG_MSK)
#define N_FLAG() (cpu.F & N_FLAG_MSK)
#define H_FLAG() (cpu.F & H_FLAG_MSK)
#define C_FLAG() (cpu.F & C_FLAG_MSK)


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
uint8_t execute() {
    uint8_t opcode = bus_read(cpu.PC);
    cpu.PC+=1;
    
    switch (opcode) {
        case 0x00:
            return 1;
        case 0x3E:
            cpu.A = bus_read(cpu.PC);
            cpu.PC+=1;
            return 2;
    }
    return 0;

}
