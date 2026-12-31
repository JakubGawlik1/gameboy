#pragma once
#include <stdbool.h>
#include <stdint.h>

bool requires_ppu_sync(uint16_t address);
bool cpu_can_access(uint16_t address);
