# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (c) 2026 IT and More Systems (SimpleGo)
include(FetchContent)

# LVGL 9.6.0: the version the Phone firmware locks (dependencies.lock).
set(LV_BUILD_CONF_PATH ${CMAKE_CURRENT_SOURCE_DIR}/lv_conf.h CACHE PATH "" FORCE)
set(LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(LV_BUILD_INSTALL OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG_INTERNAL OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(lvgl
    GIT_REPOSITORY https://github.com/lvgl/lvgl.git
    GIT_TAG        v9.6.0
    GIT_SHALLOW    TRUE)
# a local copy can be used instead: -DFETCHCONTENT_SOURCE_DIR_LVGL=/path/to/lvgl
FetchContent_MakeAvailable(lvgl)

file(GLOB TC_FONT_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/fonts/*.c)
file(GLOB TC_IMAGE_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/images/*.c)

set(TC_UI_SOURCES
    tc_ui.c tc_slide.c tc_ui_hex.c tc_ui_tap.c tc_ui_morse.c tc_ui_alpine.c tc_ui_phrases.c tc_ui_ground.c tc_ui_spell.c tc_ui_flags.c tc_draw.c tc_dock_mock.c)

add_library(tc_ui STATIC
    ${TC_UI_SOURCES}
    ${TC_FONT_SOURCES}
    ${TC_IMAGE_SOURCES})
target_include_directories(tc_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/fonts ${CMAKE_CURRENT_SOURCE_DIR}/images)
target_link_libraries(tc_ui PUBLIC tc_core lvgl)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    # our own code is held to the core's rules; the generated fonts and images are not
    set_source_files_properties(${TC_UI_SOURCES} PROPERTIES COMPILE_OPTIONS "-Wall;-Wextra;-Wno-deprecated-declarations")
endif()
set(TC_LVGL_SRC ${lvgl_SOURCE_DIR} PARENT_SCOPE)
