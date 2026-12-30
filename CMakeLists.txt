cmake_minimum_required(VERSION 3.13)

# The Pico SDK is downloaded with the first build (or set PICO_SDK_PATH).
if (NOT DEFINED ENV{PICO_SDK_PATH} AND NOT PICO_SDK_PATH)
    set(PICO_SDK_FETCH_FROM_GIT ON)
    set(PICO_SDK_FETCH_FROM_GIT_TAG 2.1.1)
endif ()
include(pico_sdk_import.cmake)

project(dk61 C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # for clang-tidy and IDEs
pico_sdk_init()

# New files in src/ are picked up automatically.
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp src/*.c)
add_executable(dk61 ${SOURCES})

# TinyUSB looks for its tusb_config.h, which lives with the USB code.
target_include_directories(dk61 PRIVATE src src/midi/usb)
target_compile_options(dk61 PRIVATE -Wall -Wextra)
# Wait for slow crystals: costs nothing and starts more reliably.
target_compile_definitions(dk61 PRIVATE PICO_XOSC_STARTUP_DELAY_MULTIPLIER=64)
target_link_libraries(dk61 PRIVATE
        pico_stdlib pico_multicore pico_unique_id pico_bootrom
        hardware_adc hardware_pio hardware_pwm hardware_flash hardware_uart hardware_watchdog hardware_sync
        tinyusb_device tinyusb_board)
pico_generate_pio_header(dk61 ${CMAKE_CURRENT_LIST_DIR}/src/device/shift_register/shift_register.pio)
# Copies the program to RAM at the start. There it always runs at the same speed, and goes on while the flash is written.
pico_set_binary_type(dk61 copy_to_ram)
option(DK61_SINGLE_CORE "Only for the simulator: everything on one core" OFF)
if (DK61_SINGLE_CORE)
    target_compile_definitions(dk61 PRIVATE DK61_SINGLE_CORE)
endif ()
pico_enable_stdio_uart(dk61 0)
pico_enable_stdio_usb(dk61 0)
pico_add_extra_outputs(dk61)

# Builds and copies the firmware to the device, see flash.sh
add_custom_target(flash
        COMMAND ${CMAKE_CURRENT_LIST_DIR}/flash.sh $<TARGET_FILE_DIR:dk61>/dk61.uf2
        DEPENDS dk61
        USES_TERMINAL)
