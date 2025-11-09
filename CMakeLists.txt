cmake_minimum_required(VERSION 3.13)

# Include Pico SDK
include($ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake)

# Project definition
project(lora_telemetry C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Initialize Pico SDK
pico_sdk_init()

# Add executable - MUST include BOTH source files
add_executable(lora_telemetry
    main.c
    rfm69_telemetry.c
)

# Enable USB stdio, disable UART stdio
pico_enable_stdio_usb(lora_telemetry 1)
pico_enable_stdio_uart(lora_telemetry 0)

# Link libraries - MUST include hardware_uart
target_link_libraries(lora_telemetry
    pico_stdlib
    hardware_spi
    hardware_adc
    hardware_uart
)

# Generate UF2/hex/bin files
pico_add_extra_outputs(lora_telemetry)
