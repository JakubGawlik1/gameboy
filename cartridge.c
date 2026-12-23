#include "cartridge.h"
#include "memory_map.h"
#include <stdbool.h>
#include <stdio.h>

#define CTYPE_ADDRESS 0x147
#define CROM_SIZE_ADDRESS 0x148
#define CRAM_SIZE_ADDRESS 0x149
#define HEADER_CHECKSUM_ADDRESS 0x14D

//Supported Cartridge Types
#define TYPE_ROM_ONLY 0x00
//Supported Rom Sizes
#define ROM_SIZE_32K 0x00
//Supported Ram Sizes
#define RAM_SIZE_0K 0x00

static uint8_t rom[ROM_END - ROM_START + 1u];
static uint8_t eram[ERAM_END - ERAM_START + 1u];

static void parse_cartridge_header();
struct CartridgeHeader{
    uint8_t Type;
    uint8_t ROM_size_code;
    uint8_t RAM_size_code;
    uint8_t Header_checksum;

};
static struct CartridgeHeader header;

uint8_t get_header_checksum(void) {
    return header.Header_checksum;
}
bool is_header_checksum_valid(void) {
    uint8_t checksum = 0;
    for (uint16_t address = 0x0134; address <= 0x014C; address++) {
        checksum = checksum - rom[address] - 1;
    }
    if (checksum != header.Header_checksum) {
        fprintf(stderr, "Checksum does not match\n");
        return false;
    }
    return true;
}
bool is_cartridge_supported(void) {
    if (header.Type != TYPE_ROM_ONLY) {
        fprintf(stderr, "Cartridge type not supported\n");
        return false;
    }
    if (header.ROM_size_code != ROM_SIZE_32K) {
        fprintf(stderr, "Cartridge rom size not supported\n");
        return false;
    }
    if (header.RAM_size_code != RAM_SIZE_0K) {
        fprintf(stderr, "Cartridge ram size not supported\n");
        return false;
    }
    return true;
}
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
    parse_cartridge_header();
    return 0;

}

static void parse_cartridge_header() {
    header.Type = rom[CTYPE_ADDRESS];
    header.ROM_size_code = rom[CROM_SIZE_ADDRESS];
    header.RAM_size_code = rom[CRAM_SIZE_ADDRESS];
    header.Header_checksum = rom[HEADER_CHECKSUM_ADDRESS];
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