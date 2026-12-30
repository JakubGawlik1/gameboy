#pragma once
#include <stdint.h>

#define DMA 0xFF46

uint8_t dma_read(uint16_t address);
void dma_write(uint16_t address, uint8_t value);
