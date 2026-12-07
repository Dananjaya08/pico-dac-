cmake_minimum_required(VERSION 3.13)

set(PICO_BOARD waveshare_rp2350_plus_16mb CACHE STRING "Pico board")
set(PICO_PLATFORM rp2350-arm-s CACHE STRING "RP2350 ARM Cortex-M33 platform")
set(PICO_COMPILER pico_arm_cortex_m33_gcc CACHE STRING "Pico SDK ARM Cortex-M33 GCC toolchain")

include(pico_sdk_import.cmake)

project(pico_dac_stage1 C CXX ASM)

if (NOT PICO_SDK_VERSION_STRING STREQUAL "2.3.1")
    message(FATAL_ERROR "Pico SDK 2.3.1 is required; found ${PICO_SDK_VERSION_STRING}")
endif ()

pico_sdk_init()

message(STATUS "Pico SDK version: ${PICO_SDK_VERSION_STRING}")
message(STATUS "Pico board: ${PICO_BOARD}")
message(STATUS "Pico platform: ${PICO_PLATFORM}")
message(STATUS "Pico toolchain file: ${CMAKE_TOOLCHAIN_FILE}")
message(STATUS "Pico target processor: ${CMAKE_SYSTEM_PROCESSOR}")
