# PicoPanel - the panel's firmware (notes/spike.md). It began as the spike's
# WiFi timing test, spike/speedtest_c, and was named for what it is in delivery
# 104 (the owner 2026-12-20 21:06); the timings are still in it. Not product
# code.
#
#   cmake -B build -DPICO_BOARD=pimoroni_pico_plus2_w_rp2350
#   cmake --build build
#
# (the WiFi from wifi.cmake at the repository's root - below)
#
# PICO_BOARD: pimoroni_pico_plus2_w_rp2350, pimoroni_presto (its screen
# too: presto_screen.c) or pico2_w. The password ends up in the .uf2:
# never pass one on.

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
set(PICO_BOARD pimoroni_presto CACHE STRING "Board type")

include(pico_sdk_import.cmake)

project(PicoPanel C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

# The WiFi: -D on the command line, else wifi.cmake at the repository's
# root (git ignores it; wifi.cmake.example shows it), else the
# environment's WIFI_SSID and WIFI_PASSWORD.
set(WIFI_FILE ${CMAKE_CURRENT_LIST_DIR}/../wifi.cmake)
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

# The word an update over the WiFi is sent with (delivery 85, update.h): set by
# UPDATE_KEY in wifi.cmake, empty without - the panel then shows a code. It
# goes into an address, so only letters, digits, - and _.
if (NOT DEFINED UPDATE_KEY)
    set(UPDATE_KEY "")
endif()
if (NOT UPDATE_KEY STREQUAL "" AND NOT UPDATE_KEY MATCHES "^[A-Za-z0-9_-][A-Za-z0-9_-][A-Za-z0-9_-][A-Za-z0-9_-][A-Za-z0-9_-][A-Za-z0-9_-][A-Za-z0-9_-][A-Za-z0-9_-]+$")
    message(FATAL_ERROR "UPDATE_KEY in wifi.cmake: 8 or more of A-Z a-z 0-9 - _")
endif()
if (UPDATE_KEY STREQUAL "your-update-key")
    message(FATAL_ERROR "wifi.cmake still has the example's your-update-key: put a word of your own in it")
endif()

# The SD card, the Presto's (delivery 12) and the ResTouch's (delivery
# 47): Carl Kugler's driver and ChaN's FatFs, vendored in lib/
# (VENDORED.txt says what and why); ffconf.h here, found first, keeps
# exFAT out.
if (PICO_BOARD STREQUAL "pimoroni_presto" OR PICO_BOARD STREQUAL "pimoroni_pico_plus2_w_rp2350"
    OR PICO_BOARD STREQUAL "pico2_w")
    # Its SDIO half is left out - after GPL 3 code, and not used (delivery 68;
    # licenses/README.md): no_sdio/ has the few names the rest asks for.
    add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/../lib/no-OS-FatFS-SD-SDIO-SPI-RPi-Pico/src
                     ${CMAKE_BINARY_DIR}/sdcard)

    # SQLite 3.55.0, vendored in lib/sqlite (VENDORED.txt) - the card's book
    # catalogue (delivery 46, catalog.c). No OS of its own (sqlport.c gives
    # it FatFs, PSRAM and a stack); one user on core 0, no threads; no WAL
    # (it needs shared memory), no extensions; temporary files in memory;
    # FULL auto_vacuum (deleted rows' pages given back - the owner's
    # "it grows"); built for size, the SDK's flags only (vendored code is
    # not held to -Wall -Wextra).
    add_library(sqlite3 STATIC ${CMAKE_CURRENT_LIST_DIR}/../lib/sqlite/sqlite3.c)
    target_include_directories(sqlite3 PUBLIC ${CMAKE_CURRENT_LIST_DIR}/../lib/sqlite)
    target_compile_definitions(sqlite3 PUBLIC
        SQLITE_OS_OTHER=1 SQLITE_THREADSAFE=0 SQLITE_ENABLE_MEMSYS5
        SQLITE_OMIT_LOAD_EXTENSION SQLITE_OMIT_WAL SQLITE_DEFAULT_MEMSTATUS=0
        SQLITE_TEMP_STORE=3 SQLITE_OMIT_DEPRECATED SQLITE_DQS=0 SQLITE_OMIT_SHARED_CACHE
        SQLITE_MAX_MMAP_SIZE=0 SQLITE_DEFAULT_AUTOVACUUM=1 SQLITE_OMIT_JSON
        SQLITE_DEFAULT_PAGE_SIZE=4096 SQLITE_DEFAULT_LOCKING_MODE=1)
    target_compile_options(sqlite3 PRIVATE -Os)
endif()

# One firmware: its name, the target. Everything but the screen's code
# is the same for every firmware made here.
# A trial (delivery 25): lwIP's LWIP_NETIF_TX_SINGLE_PBUF off - every
# tcp_write no longer copies, a book and the memory test sent from where
# they lie (lwipopts.h). Off by default; on from the command line:
#   cmake -S . -B build-nocopy ... -DSPEEDTEST_NO_COPY=ON
option(SPEEDTEST_NO_COPY "Send without lwIP's copy (TX_SINGLE_PBUF off)" OFF)
# The ResTouch's picture turned 180 degrees (delivery 48), from the
# command line: -DPICOPANEL_ROTATE_180=ON (the build folder keeps it).
option(PICOPANEL_ROTATE_180 "Turn the ResTouch's picture 180 degrees" OFF)

# The WiFi set from a phone, and kept in the board's flash (delivery 68,
# setup.h), for the boards with a screen; Nayuki's QR codes (lib/qrcodegen,
# VENDORED.txt); and what stands for the SD driver's SDIO half (no_sdio/).
set(QRCODEGEN ${CMAKE_CURRENT_LIST_DIR}/../lib/qrcodegen)
set(SETUP_SOURCES setup.c portal.c store.c ident.c cardlib.c factory.c update.c canvas.c keys.c touch.c aim.c touchtest.c wifiui.c home.c menu.c library.c pairui.c count.c textui.c licenses.c no_sdio/no_sdio.c ${QRCODEGEN}/qrcodegen.c)

function(picopanel_firmware name)
    add_executable(${name} main.c clock.c knock.c)
    if (SPEEDTEST_NO_COPY)
        target_compile_definitions(${name} PRIVATE SPEEDTEST_TX_SINGLE_PBUF=0)
    endif()

    target_compile_definitions(${name} PRIVATE
        WIFI_SSID=\"${WIFI_SSID}\"
        WIFI_PASSWORD=\"${WIFI_PASSWORD}\"
        BOARD_NAME=\"${PICO_BOARD}\"
        CYW43_HOST_NAME=\"PicoPanel\"
        UPDATE_KEY=\"${UPDATE_KEY}\"
    )

    # The header the boot ROM reads has a version in it: update.c counts it up
    # with each update, so that the newer of the two copies is started.
    target_compile_definitions(${name} PRIVATE PICO_CRT0_VERSION_MAJOR=1 PICO_CRT0_VERSION_MINOR=0)

    # Each core's stack 4 KB, the whole of its scratch bank (the SDK's
    # own 2 KB until delivery 51; core 1's follows this unless
    # PICO_CORE1_STACK_SIZE says otherwise). The code review reckoned
    # core 0 at some 3.1 KB at a book's end - past its 2 KB, held only by
    # the unused half of the bank below. No SRAM is taken from the heap:
    # the banks are the stacks' own. main.c sets core 0's stack limit at
    # its bottom (stack_guard).
    target_compile_definitions(${name} PRIVATE PICO_STACK_SIZE=0x1000)

    # lwipopts.h here; version.h at the repository's root.
    target_include_directories(${name} PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
        ${CMAKE_CURRENT_LIST_DIR}/..
        ${CMAKE_CURRENT_LIST_DIR}/no_sdio
        ${QRCODEGEN}
    )

    # lwIP by polling: one loop, no RTOS - the simplest for a timing.
    target_link_libraries(${name}
        pico_stdlib
        pico_cyw43_arch_lwip_poll
        pico_lwip_sntp
    )

    # The screen (screen.h), core 1's:
    # - the Presto's (delivery 06): its feed in PIO and DMA, its picture
    #   240 x 240 in SRAM so that lwIP's buffers stay in SRAM too
    #   (delivery 12, PRESTO_LWIP_SRAM - in PSRAM they cost a third of
    #   the speed, spike.md 7); its SD card (card.c); and epubunum's
    #   link, a BookManager to the SHIELD (link.c, sha256.c - delivery 15);
    # - the ResTouch 3.5's (delivery 09) for the W boards that sit on it:
    #   an ILI9488 on SPI1, fed by DMA; its card on the same SPI1
    #   (delivery 47), so the card, the link and the catalogue too -
    #   SQLite's memory in PSRAM on the Plus 2 W, in SRAM on the Pico 2 W
    #   (SQL_PSRAM, sqlport.c).
    if (PICO_BOARD STREQUAL "pimoroni_presto")
        target_sources(${name} PRIVATE presto_screen.c card.c link.c sha256.c catalog.c sqlport.c ${SETUP_SOURCES})
        pico_generate_pio_header(${name} ${CMAKE_CURRENT_LIST_DIR}/presto_st7701.pio)
        target_compile_definitions(${name} PRIVATE SCREEN_PRESTO=1 PRESTO_LWIP_SRAM=1 CARD=1)
        target_link_libraries(${name}
            pico_multicore
            hardware_pio
            hardware_dma
            hardware_spi
            hardware_pwm
            hardware_i2c
            hardware_psram
            no-OS-FatFS-SD-SDIO-SPI-RPi-Pico
            pico_rand
            pico_flash
            hardware_flash
            pico_unique_id
            sqlite3
        )
    elseif (PICO_BOARD STREQUAL "pimoroni_pico_plus2_w_rp2350" OR PICO_BOARD STREQUAL "pico2_w")
        target_sources(${name} PRIVATE restouch_screen.c card.c link.c sha256.c catalog.c sqlport.c ${SETUP_SOURCES})
        target_compile_definitions(${name} PRIVATE SCREEN_RESTOUCH=1 CARD=1)
        if (PICOPANEL_ROTATE_180)
            target_compile_definitions(${name} PRIVATE RESTOUCH_ROTATE_180=1)
        endif()
        target_link_libraries(${name}
            pico_multicore
            hardware_dma
            hardware_spi
            hardware_pwm
            no-OS-FatFS-SD-SDIO-SPI-RPi-Pico
            pico_rand
            pico_flash
            hardware_flash
            pico_unique_id
            sqlite3
        )
        if (PICO_BOARD STREQUAL "pimoroni_pico_plus2_w_rp2350")
            target_link_libraries(${name} hardware_psram)
        else()
            # no PSRAM: SQLite's memory in SRAM, the ring a slot shorter
            target_compile_definitions(${name} PRIVATE SQL_PSRAM=0 CARD_SLOTS=3)
        endif()
    endif()

    # A packet handed to lwIP by the radio's driver goes through main.c's
    # guard first: never one inside another (delivery 70).
    target_link_options(${name} PRIVATE LINKER:--wrap=cyw43_cb_process_ethernet)

    # The board's prints go to USB serial.
    pico_enable_stdio_usb(${name} 1)
    pico_enable_stdio_uart(${name} 0)

    pico_add_extra_outputs(${name})
endfunction()

# PicoPanel.uf2 (and PicoPanel.bin, for /update): for every board.
picopanel_firmware(PicoPanel)

# Our own files with all of gcc's usual warnings (the SDK's are built as
# the SDK builds them): a build with a warning is not delivered.
set_source_files_properties(main.c clock.c knock.c presto_screen.c restouch_screen.c card.c link.c sha256.c catalog.c sqlport.c setup.c portal.c store.c ident.c cardlib.c factory.c update.c canvas.c keys.c touch.c aim.c touchtest.c wifiui.c home.c menu.c library.c pairui.c count.c textui.c licenses.c no_sdio/no_sdio.c PROPERTIES
    COMPILE_OPTIONS "-Wall;-Wextra")
