# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (c) 2026 IT and More Systems (SimpleGo)
#
# Tradecraft as a component of the SimpleGo Phone. It brings all its fonts.
# The Phone's Inter fonts of the same sizes carry fewer kerning pairs: with
# them a hint on the semaphore page wrapped under the pictures.

set(_root "${CMAKE_CURRENT_LIST_DIR}/..")
get_filename_component(_root "${_root}" ABSOLUTE)

set(_srcs "${_root}/phone/tc_phone.c")
foreach(_c tc_utf8 tc_seq tc_hex tc_tap tc_morse tc_alpine tc_tables tc_texts tc_i18n tc_phrases tc_flags tc_app)
    list(APPEND _srcs "${_root}/core/src/${_c}.c")
endforeach()
foreach(_u tc_ui tc_slide tc_ui_hex tc_ui_tap tc_ui_morse tc_ui_alpine tc_ui_phrases tc_ui_ground tc_ui_spell tc_ui_flags tc_draw)
    list(APPEND _srcs "${_root}/ui/${_u}.c")
endforeach()

# the App's own pictures; the Dock's are the PC's copy of the host's Dock
file(GLOB _images "${_root}/ui/images/tc_img_*.c")
file(GLOB _fonts "${_root}/ui/fonts/tc_font_*.c")

set(_defs TC_NO_DOCK_MOCK)

set(_all ${_srcs} ${_images} ${_fonts})
# the Phone may be built without this App (CONFIG_SIMPLEGO_APP_TRADECRAFT)
if(NOT CMAKE_BUILD_EARLY_EXPANSION AND NOT CONFIG_SIMPLEGO_APP_TRADECRAFT)
    set(_all)
endif()

idf_component_register(
    SRCS ${_all}
    INCLUDE_DIRS "${_root}/phone/include"
    PRIV_INCLUDE_DIRS "${_root}/core/include" "${_root}/ui/fonts" "${_root}/ui/images"
    REQUIRES sg_app_sdk
    PRIV_REQUIRES lvgl__lvgl heap
    LDFRAGMENTS "${_root}/phone/linker.lf")

if(_all)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE ${_defs})
endif()
