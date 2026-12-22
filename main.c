#include "stdio.h"
#include <stdint.h>

struct CPU {
    uint8_t A, B, C, D, E, F, H, L;
    uint16_t PC, SP;
};

uint8_t execute();

const uint8_t rom[] = {
    0x3E, 0x42,
    0x06, 0x10,
    0x80,
    0x00
};
static struct CPU cpu;

int main(void) {
    
    execute();
    printf("%d\n", cpu.A);

    return 0;
}

uint8_t execute() {
    uint8_t opcode = rom[cpu.PC];
    cpu.PC+=1;
    
    switch (opcode) {
        case 0x00:
            return 1;
        case 0x3E:
            cpu.A = rom[cpu.PC];
            cpu.PC+=1;
            return 2;
    }
    return 0;

}
