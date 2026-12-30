#include "dma.h"

static uint8_t registers[1];

uint8_t dma_read(uint16_t address) {
    if (address == DMA) {
        return registers[0];
    }
    return 0xFF;
}

void dma_write(uint16_t address, uint8_t value) {
    if (address == DMA) {
        registers[0] = value;
    }
}
