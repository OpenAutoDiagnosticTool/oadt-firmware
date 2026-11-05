# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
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
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico2 CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(v1_prototype C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1

add_executable(v1_prototype 
v1_prototype.cpp 
can/MCP2515.cpp
terminal/USB_Terminal.cpp
menus/MainMenu.cpp
menus/ConfigMenu.cpp
menus/SensorMenu.cpp
menus/DTCMenu.cpp
obd/OBDParser.cpp)

pico_set_program_name(v1_prototype "v1_prototype")
pico_set_program_version(v1_prototype "0.1")

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(v1_prototype 0)
pico_enable_stdio_usb(v1_prototype 1)

# Add the standard library to the build
target_link_libraries(v1_prototype
        pico_stdlib)

# Add the standard include files to the build
target_include_directories(v1_prototype PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

# Add any user requested libraries
target_link_libraries(v1_prototype 
        hardware_spi
        hardware_watchdog
        )

pico_add_extra_outputs(v1_prototype)

