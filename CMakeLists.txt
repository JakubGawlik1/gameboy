cmake_minimum_required(VERSION 3.16)
project(gameboy LANGUAGES C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(CPU_SOURCES cpu.c sync.c)
set(BUS_SOURCES
    bus.c cartridge.c interrupts.c io.c
    joypad.c serial.c timer.c apu.c ppu.c dma.c boot_rom.c
)
add_executable(gameboy main.c ${CPU_SOURCES} ${BUS_SOURCES})
target_include_directories(gameboy PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

include(CTest)
if(BUILD_TESTING)
    add_executable(test_bus tests/test_bus.c ${BUS_SOURCES})
    target_include_directories(test_bus PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    foreach(test_case IN ITEMS ram echo rom no_eram io)
        add_test(NAME bus.${test_case} COMMAND test_bus ${test_case})
    endforeach()

    function(add_cpu_test_target block)
        add_executable(test_${block} tests/test_${block}.c ${CPU_SOURCES} interrupts.c ppu.c)
        target_compile_definitions(test_${block} PRIVATE CPU_TEST)
        target_include_directories(test_${block} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    endfunction()

    add_cpu_test_target(block0)
    add_test(NAME cpu.block0 COMMAND test_block0)
    add_cpu_test_target(timing)
    add_test(NAME cpu.timing COMMAND test_timing)

    function(add_cpu_tests block first last)
        add_cpu_test_target(${block})
        foreach(opcode RANGE ${first} ${last})
            math(EXPR hex_opcode "${opcode}" OUTPUT_FORMAT HEXADECIMAL)
            add_test(NAME cpu.${block}.${hex_opcode} COMMAND test_${block} ${hex_opcode})
        endforeach()
    endfunction()

    add_cpu_tests(block1 64 127)
    add_cpu_tests(block2 128 191)
endif()
