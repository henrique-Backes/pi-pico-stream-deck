# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.2.0)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.2.0-a4)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(stream_deck C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1

add_executable(stream_deck 
    stream_deck.c 
    keypad/keypad.c
    usb_hid/usb_hid.c
    flash_storage/flash_storage.c
    json_protocol/json_protocol.c
    cJSON-master/cJSON-master/cJSON.c
)

pico_set_program_name(stream_deck "stream_deck")
pico_set_program_version(stream_deck "0.1")

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(stream_deck 1)
pico_enable_stdio_usb(stream_deck 0)

# Add the standard library to the build
target_link_libraries(stream_deck
        pico_stdlib
        tinyusb_device
        tinyusb_board
        hardware_flash
        hardware_sync
)

# Add the standard include files to the build
target_include_directories(stream_deck PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
        ${CMAKE_CURRENT_LIST_DIR}/keypad
        ${CMAKE_CURRENT_LIST_DIR}/usb_hid
        ${CMAKE_CURRENT_LIST_DIR}/flash_storage
        ${CMAKE_CURRENT_LIST_DIR}/json_protocol
        ${CMAKE_CURRENT_LIST_DIR}/cJSON-master/cJSON-master
)

pico_add_extra_outputs(stream_deck)

