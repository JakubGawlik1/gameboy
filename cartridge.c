#include "cartridge.h"
#include "memory_map.h"
#include <stdio.h>

static uint8_t rom[ROM_END - ROM_START + 1u];
static uint8_t eram[ERAM_END - ERAM_START + 1u];

uint8_t load_cartridge(const char* filename) {
    FILE *file = fopen(filename, "rb");

    if (file == NULL) {
        perror("fopen");
        return 1;
    }

    size_t bytes_read = fread(rom, sizeof(uint8_t), sizeof(rom), file);

    if (bytes_read != sizeof(rom) || fgetc(file) != EOF || ferror(file)) {
        fprintf(stderr, "Invalid ROM size or read error\n");
        fclose(file);
        return 1;
    }

    fclose(file);
    return 0;

}


uint8_t cartridge_read(uint16_t address) {
    if (address <= ROM_END) {
        return rom[address - ROM_START];
    }
    if (address >= ERAM_START && address <= ERAM_END) {
        return eram[address - ERAM_START];
    }
    return -1;
}
void cartridge_write(uint16_t address, uint8_t value) {
    if (address <= ROM_END) {
        return;
    }
    if (address >= ERAM_START && address <= ERAM_END) {
        eram[address - ERAM_START] = value;
    }
    
}