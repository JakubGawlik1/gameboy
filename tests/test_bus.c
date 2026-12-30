#include "bus.h"
#include "cartridge.h"
#include "interrupts.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void expect_byte(uint16_t address, uint8_t expected) {
    uint8_t actual = bus_read(address);
    if (actual != expected) {
        fprintf(stderr, "0x%04X: expected 0x%02X, got 0x%02X\n",
                address, expected, actual);
        exit(EXIT_FAILURE);
    }
}

static void test_ram(void) {
    // Keep the expected DMG addresses independent of memory_map.h.
    const struct { uint16_t first, last; } ranges[] = {
        {0x8000, 0x9FFF}, // VRAM
        {0xC000, 0xDFFF}, // WRAM
        {0xFE00, 0xFE9F}, // OAM
        {0xFF80, 0xFFFE}, // HRAM
    };

    // Write all regions before reading any. The two passes distinguish
    // addresses that share either their high byte or their low byte.
    for (unsigned shift = 0; shift <= 8; shift += 8) {
        for (size_t i = 0; i < sizeof ranges / sizeof ranges[0]; i++) {
            for (uint16_t a = ranges[i].first; a <= ranges[i].last; a++) {
                bus_write(a, (uint8_t)((a >> shift) ^ 0x55));
            }
        }
        for (size_t i = 0; i < sizeof ranges / sizeof ranges[0]; i++) {
            for (uint16_t a = ranges[i].first; a <= ranges[i].last; a++) {
                expect_byte(a, (uint8_t)((a >> shift) ^ 0x55));
            }
        }
    }
}

static void test_io(void) {
    // Give each register a distinct value to detect overlapping mappings.
    for (uint16_t a = 0xFF00; a <= 0xFF7F; a++) {
        bus_write(a, (uint8_t)(a ^ 0x55));
    }
    for (uint16_t a = 0xFF00; a <= 0xFF7F; a++) {
        bool mapped = a <= 0xFF02 || (a >= 0xFF04 && a <= 0xFF07) ||
                      (a >= 0xFF0F && a <= 0xFF26 && a != 0xFF15 && a != 0xFF1F) ||
                      (a >= 0xFF30 && a <= 0xFF4B) || a == 0xFF50;
        expect_byte(a, mapped ? (uint8_t)(a ^ 0x55) : 0xFF);
    }

    // Both the bus and the interrupt controller must see the same IF register.
    bus_write(0xFFFF, INT_TIMER);
    bus_write(0xFF0F, INT_TIMER | INT_VBLANK);
    if (interrupts_pending() != INT_TIMER) {
        fprintf(stderr, "Expected only the timer interrupt to be pending\n");
        exit(EXIT_FAILURE);
    }
    clear_IF_flag(INT_TIMER);
    expect_byte(0xFF0F, INT_VBLANK);
    expect_byte(0xFFFF, INT_TIMER);
}

static void test_echo(void) {
    for (uint16_t a = 0xC000; a <= 0xDDFF; a++) {
        uint16_t echo = a + 0x2000;
        bus_write(a, 0x42);
        expect_byte(echo, 0x42);
        bus_write(echo, 0x37);
        expect_byte(a, 0x37);
    }

    // The mirror ends at 0xFDFF. OAM must not alias the rest of WRAM.
    bus_write(0xDE00, 0x12);
    bus_write(0xFE00, 0x34);
    expect_byte(0xDE00, 0x12);
    expect_byte(0xFE00, 0x34);
}

static const uint8_t rom[0x8000] = {
    [0x0000] = 0x12, [0x3FFF] = 0x34, [0x4000] = 0x56, [0x7FFF] = 0x78,
    [0x014D] = 0xE7, // Header checksum for 25 zero bytes (ROM ONLY, no RAM).
};

static void load_test_rom(const char *path) {
    FILE *file = fopen(path, "wbx");
    if (!file) {
        perror(path);
        exit(EXIT_FAILURE);
    }
    size_t written = fwrite(rom, 1, sizeof rom, file);
    int closed = fclose(file);
    bool loaded = written == sizeof rom && closed == 0 && load_cartridge(path) == 0;
    if (remove(path) != 0 || !loaded || !is_cartridge_supported() || !is_header_checksum_valid()) {
        fprintf(stderr, "Failed to prepare test ROM: %s\n", path);
        exit(EXIT_FAILURE);
    }
}

static void test_rom(void) {
    load_test_rom("test_bus_rom.gb");
    for (uint16_t a = 0; a < sizeof rom; a++) {
        expect_byte(a, rom[a]);
        bus_write(a, 0xAB);
        expect_byte(a, rom[a]);
    }
}

static void test_no_eram(void) {
    load_test_rom("test_bus_no_eram.gb");
    // No cartridge RAM: writes must not change the value read back.
    const uint16_t addresses[] = {0xA000, 0xBFFF};
    for (size_t i = 0; i < sizeof addresses / sizeof addresses[0]; i++) {
        uint16_t a = addresses[i];
        uint8_t before = bus_read(a);
        bus_write(a, before == 0x42 ? 0x37 : 0x42);
        expect_byte(a, before);
    }
}

int main(int argc, char **argv) {
    if (argc != 2) {
        return EXIT_FAILURE;
    }
    if (strcmp(argv[1], "ram") == 0) {
        test_ram();
    } else if (strcmp(argv[1], "io") == 0) {
        test_io();
    } else if (strcmp(argv[1], "echo") == 0) {
        test_echo();
    } else if (strcmp(argv[1], "rom") == 0) {
        test_rom();
    } else if (strcmp(argv[1], "no_eram") == 0) {
        test_no_eram();
    } else {
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
