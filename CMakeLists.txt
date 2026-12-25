# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (c) 2026 IT and More Systems (SimpleGo)
# On the SimpleGo Phone this folder is an ESP-IDF component (the Phone's
# component manager brings it in); on a PC it is a project of its own.
if(ESP_PLATFORM)
    include(${CMAKE_CURRENT_LIST_DIR}/phone/component.cmake)
    return()
endif()

cmake_minimum_required(VERSION 3.16)
project(simplego_app_tradecraft VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(TC_BUILD_TESTS "Build the PC tests of the core" ON)
option(TC_BUILD_UI "Build the LVGL UI and the PNG renderer (fetches LVGL 9.6.0)" ON)

# ---- core: portable C11, no allocation, no platform headers ---------------
add_library(tc_core STATIC
    core/src/tc_utf8.c
    core/src/tc_seq.c
    core/src/tc_hex.c
    core/src/tc_tap.c
    core/src/tc_morse.c
    core/src/tc_alpine.c
    core/src/tc_tables.c
    core/src/tc_texts.c
    core/src/tc_i18n.c
    core/src/tc_phrases.c
    core/src/tc_flags.c
    core/src/tc_app.c)
target_include_directories(tc_core PUBLIC core/include)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(tc_core PRIVATE -Wall -Wextra -Wshadow -Wconversion -Wno-sign-conversion -Werror)
endif()

if(TC_BUILD_TESTS)
    enable_testing()
    add_executable(tc_tests
        tests/test_main.c tests/test_util.c
        tests/test_hex.c tests/test_hex_player.c tests/test_tap.c
        tests/test_morse.c tests/test_morse_practice.c tests/test_alpine.c
        tests/test_flash.c tests/test_tables.c tests/test_i18n.c tests/test_app.c)
    target_link_libraries(tc_tests PRIVATE tc_core)
    target_compile_definitions(tc_tests PRIVATE __USE_MINGW_ANSI_STDIO=1
        TC_VECTOR_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/vectors")
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(tc_tests PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME core COMMAND tc_tests --table ${CMAKE_BINARY_DIR}/test-table.md)
endif()

if(TC_BUILD_UI)
    add_subdirectory(ui)
    add_subdirectory(ports/pc)
endif()
