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

project(pinoise C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1

add_executable(pinoise
        pinoise.cpp
        bootsel.cpp
        noise.cpp
        sounds.cpp
        qoa_impl.c
)

# info_field(VAR file key): VAR gets the value of key= in a sample's .info file,
# which a sample must have.
function(info_field var info key)
    file(STRINGS ${info} line REGEX "^${key}=")
    string(REPLACE "${key}=" "" value "${line}")
    if(value STREQUAL "")
        message(FATAL_ERROR "No ${key} in ${info}")
    endif()
    set(${var} ${value} PARENT_SCOPE)
endfunction()

# add_sample(PREFIX file.qoa): embeds a sample from sounds/qoa/. Defines
# PREFIX_QOA (its path) and, from its .info file, PREFIX_RATE_HZ,
# PREFIX_PREEMPHASIS and PREFIX_MATCH_DB (the gain that levels it to the rest).
function(add_sample prefix qoa)
    string(REGEX REPLACE "\\.qoa$" ".info" info ${qoa})
    info_field(rate ${info} rate_hz)
    info_field(preemphasis ${info} preemphasis)
    info_field(match ${info} match_db)
    target_compile_definitions(
        pinoise PRIVATE
        ${prefix}_QOA="${qoa}"
        ${prefix}_RATE_HZ=${rate}
        ${prefix}_PREEMPHASIS=${preemphasis}
        ${prefix}_MATCH_DB=${match}
    )
    set_property(SOURCE sounds.cpp APPEND PROPERTY OBJECT_DEPENDS ${qoa})
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${info})
endfunction()

# NOISE_MATCH_DB: the same gain for the generated brown noise, from
# sounds/noise.info.
info_field(noise_match ${CMAKE_CURRENT_LIST_DIR}/sounds/noise.info match_db)
target_compile_definitions(pinoise PRIVATE NOISE_MATCH_DB=${noise_match})
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/sounds/noise.info)

set(SOUNDS ${CMAKE_CURRENT_LIST_DIR}/sounds/qoa)
add_sample(RAIN ${SOUNDS}/loops/553390__legnalegna55__rain-sound-effect-gentle-rain-on-window.qoa)
add_sample(THUNDER ${SOUNDS}/stingers/744723__emulius__thunder-08.qoa)

pico_set_program_name(pinoise "pinoise")
pico_set_program_version(pinoise "0.1")

# Generate PIO header
pico_generate_pio_header(pinoise ${CMAKE_CURRENT_LIST_DIR}/i2s.pio)

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(pinoise 0)
pico_enable_stdio_usb(pinoise 1)

# Add the standard library to the build
target_link_libraries(pinoise
        pico_stdlib)

# Add the standard include files to the build
target_include_directories(pinoise PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
        ${CMAKE_CURRENT_LIST_DIR}/third_party/qoa
)

# Add any user requested libraries
target_link_libraries(pinoise 
        hardware_pio
        hardware_clocks
        hardware_dma
        hardware_watchdog
        )

pico_add_extra_outputs(pinoise)

