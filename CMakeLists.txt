cmake_minimum_required(VERSION 3.13)

include(pico_sdk_import.cmake)

project(HW8_spi_ram C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

add_executable(HW8_spi_ram HW8.c)

target_link_libraries(HW8_spi_ram
    pico_stdlib
    hardware_spi
    m
)

pico_add_extra_outputs(HW8_spi_ram)

pico_enable_stdio_usb(HW8_spi_ram 1)
pico_enable_stdio_uart(HW8_spi_ram 0)
