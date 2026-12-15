# speedtest - the WiFi timing in C (notes/spike.md). Not product code.
#
#   cmake -B build -DPICO_BOARD=pimoroni_pico_plus2_w_rp2350
#   cmake --build build
#
# (the WiFi from wifi.cmake at the repository's root - below)
#
# PICO_BOARD: pimoroni_pico_plus2_w_rp2350 (the ResTouch's) or
# pimoroni_presto. The password ends up in the .uf2: never pass one on.

cmake_minimum_required(VERSION 3.13)

# The block below is the one Raspberry Pi's VS Code extension ("Raspberry
# Pi Pico") writes into a project, word for word, so that it takes this
# folder as a Pico project without editing it: where the extension has
# installed SDK 2.3.1 (in .pico-sdk in the user's home - Windows too), it
# is used; elsewhere nothing happens and PICO_SDK_PATH is used. The
# versions are the extension's bundle for SDK 2.3.1. Keep it first.

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================

# The board, when none is given: the Plus 2 W. (The extension's board
# choice sets this cache entry.)
set(PICO_BOARD pimoroni_pico_plus2_w_rp2350 CACHE STRING "Board type")

include(pico_sdk_import.cmake)

project(speedtest C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

# The WiFi: -D on the command line, else wifi.cmake at the repository's
# root (git ignores it; wifi.cmake.example shows it), else the
# environment's WIFI_SSID and WIFI_PASSWORD.
set(WIFI_FILE ${CMAKE_CURRENT_LIST_DIR}/../../wifi.cmake)
if ((NOT DEFINED WIFI_SSID OR NOT DEFINED WIFI_PASSWORD) AND EXISTS ${WIFI_FILE})
    include(${WIFI_FILE})
endif()
if (NOT DEFINED WIFI_SSID AND DEFINED ENV{WIFI_SSID})
    set(WIFI_SSID $ENV{WIFI_SSID})
endif()
if (NOT DEFINED WIFI_PASSWORD AND DEFINED ENV{WIFI_PASSWORD})
    set(WIFI_PASSWORD $ENV{WIFI_PASSWORD})
endif()
if (NOT DEFINED WIFI_SSID OR NOT DEFINED WIFI_PASSWORD)
    message(FATAL_ERROR "Give the WiFi: wifi.cmake at the repository's root "
                        "(see wifi.cmake.example), or -DWIFI_SSID=... -DWIFI_PASSWORD=...")
endif()
# wifi.cmake.example's own words left in: the board would look for a
# network called your-ssid for ever (2026-12-15) - stopped here instead.
if (WIFI_SSID STREQUAL "your-ssid" OR WIFI_PASSWORD STREQUAL "your-password")
    message(FATAL_ERROR "wifi.cmake still has the example's your-ssid / your-password: "
                        "put the network's name and password in it")
endif()

add_executable(speedtest main.c)

target_compile_definitions(speedtest PRIVATE
    WIFI_SSID=\"${WIFI_SSID}\"
    WIFI_PASSWORD=\"${WIFI_PASSWORD}\"
    BOARD_NAME=\"${PICO_BOARD}\"
    CYW43_HOST_NAME=\"speedtest\"
)

# lwipopts.h here; version.h at the repository's root.
target_include_directories(speedtest PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/../..
)

# lwIP by polling: one loop, no RTOS - the simplest for a timing.
target_link_libraries(speedtest
    pico_stdlib
    pico_cyw43_arch_lwip_poll
)

# The board's prints go to USB serial.
pico_enable_stdio_usb(speedtest 1)
pico_enable_stdio_uart(speedtest 0)

pico_add_extra_outputs(speedtest)
