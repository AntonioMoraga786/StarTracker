cmake_minimum_required(VERSION 3.13)
include(pico_sdk_import.cmake)

project(StarTracker)
pico_sdk_init()

add_executable(StarTracker main.c)

target_link_libraries(StarTracker
    pico_stdlib
    hardware_clocks
)

pico_add_extra_outputs(StarTracker)

pico_enable_stdio_usb(StarTracker 1)
pico_enable_stdio_uart(StarTracker 0)