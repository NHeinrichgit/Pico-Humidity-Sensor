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
set(sdkVersion 2.3.1)
set(toolchainVersion RISCV_PICO_2_3_1_0)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico2_w CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(humidity_sensor C CXX ASM)

set(PICO_CXX_ENABLE_EXCEPTIONS 1)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1

add_executable(humidity_sensor
        main.cpp
        logging.cpp
        dht22.cpp
        ble_func.cpp
        ble_timer.cpp
        )

pico_set_program_name(humidity_sensor "humidity_sensor")
pico_set_program_version(humidity_sensor "0.1")

# no_flash means the target is to run from RAM
#pico_set_binary_type(humidity_sensor no_flash)

# Modify the below lines to enable/disable output over UART/USB
#pico_enable_stdio_uart(humidity_sensor 1)
pico_enable_stdio_usb(humidity_sensor 1)
# Add the standard library to the build
target_link_libraries(humidity_sensor PRIVATE
        pico_stdlib
        hardware_timer
        pico_cyw43_arch_none
        pico_btstack_ble
        pico_btstack_cyw43
        )

target_include_directories(humidity_sensor PRIVATE
    ${CMAKE_CURRENT_LIST_DIR} # for btstack config
)
pico_btstack_make_gatt_header(humidity_sensor PRIVATE "${CMAKE_CURRENT_LIST_DIR}/humidity_sensor.gatt")

pico_add_extra_outputs(humidity_sensor)