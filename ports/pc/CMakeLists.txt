# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (c) 2026 IT and More Systems (SimpleGo)
add_executable(tc_render render_main.c)
target_link_libraries(tc_render PRIVATE tc_ui)
target_include_directories(tc_render PRIVATE ${TC_LVGL_SRC}/src ${TC_LVGL_SRC}/src/misc ${TC_LVGL_SRC}/src/libs/lodepng)
target_compile_definitions(tc_render PRIVATE __USE_MINGW_ANSI_STDIO=1)

if(TC_BUILD_TESTS)
    # renders every screen, drives the real UI with synthetic touches and
    # fails if a gesture does not do what the design says
    add_test(NAME ui_scenario COMMAND tc_render ${CMAKE_BINARY_DIR}/shots)
endif()

if(TC_BUILD_TESTS)
    # data/arabic_forms.txt must be what LVGL's shaper really produces for the phrases
    add_test(NAME arabic_forms_current
        COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:tc_render> -DOUT=${CMAKE_BINARY_DIR}/arabic_forms.txt
                -DREF=${CMAKE_SOURCE_DIR}/data/arabic_forms.txt -P ${CMAKE_SOURCE_DIR}/ports/pc/check_forms.cmake)
endif()
