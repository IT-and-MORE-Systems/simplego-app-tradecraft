# SPDX-License-Identifier: AGPL-3.0-only
execute_process(COMMAND ${EXE} --arabic-forms ${OUT} RESULT_VARIABLE r OUTPUT_QUIET)
if(NOT r EQUAL 0)
    message(FATAL_ERROR "tc_render --arabic-forms failed")
endif()
execute_process(COMMAND ${CMAKE_COMMAND} -E compare_files ${OUT} ${REF} RESULT_VARIABLE d)
if(NOT d EQUAL 0)
    message(FATAL_ERROR "data/arabic_forms.txt is stale: run tc_render --arabic-forms data/arabic_forms.txt and tools/gen_fonts.py")
endif()
