cmake_minimum_required(VERSION 3.16)
project(gameboy LANGUAGES C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(gameboy main.c bus.c cpu.c cartridge.c)
target_include_directories(gameboy PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

include(CTest)
if(BUILD_TESTING)
    add_executable(test_bus tests/test_bus.c bus.c cartridge.c)
    target_include_directories(test_bus PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    foreach(test_case IN ITEMS ram echo rom no_eram)
        add_test(NAME bus.${test_case} COMMAND test_bus ${test_case})
    endforeach()
endif()
