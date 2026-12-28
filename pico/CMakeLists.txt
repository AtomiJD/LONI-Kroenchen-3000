cmake_minimum_required(VERSION 3.13)
include($ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake)
project(loni2 C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
pico_sdk_init()

add_executable(loni2 main.cpp littlefs/lfs.c littlefs/lfs_util.c)
target_compile_options(loni2 PRIVATE -O2 -Wall -Wextra -fstack-usage)
target_compile_definitions(loni2 PRIVATE
    # LittleFS darf nichts in die Antworten über USB schreiben.
    LFS_NO_DEBUG LFS_NO_WARN LFS_NO_ERROR LFS_NO_ASSERT
    # Ein ganzer SRAM-Block. Darunter liegt der ungenutzte Block für Kern 1.
    PICO_STACK_SIZE=0x1000
    # Auch Programme bedienen, die beim Öffnen der Schnittstelle kein DTR setzen.
    PICO_STDIO_USB_CONNECTION_WITHOUT_DTR=1)
target_link_libraries(loni2 pico_stdlib pico_flash pico_rand hardware_flash hardware_spi)
if (PICO_BOARD STREQUAL "pico2_w")
    target_link_libraries(loni2 pico_cyw43_arch_none)
endif()
pico_enable_stdio_usb(loni2 1)
pico_enable_stdio_uart(loni2 0)
pico_set_program_name(loni2 "LONI Kroenchen 3000")
pico_set_program_version(loni2 "2.0")
pico_add_extra_outputs(loni2)
