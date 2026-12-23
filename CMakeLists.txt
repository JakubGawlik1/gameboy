cmake_minimum_required(VERSION 3.16)
project(gameboy LANGUAGES C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(gameboy main.c bus.c cpu.c cartridge.c)
target_include_directories(gameboy PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
set_target_properties(gameboy PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
