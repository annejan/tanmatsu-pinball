# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: MIT
#
# The tables of Pinball Illusions as an ESP-IDF component. sources.cmake lists
# what a PC builds too.

include(${CMAKE_CURRENT_LIST_DIR}/sources.cmake)
idf_component_register(SRCS ${ILL_SRCS} INCLUDE_DIRS .)
if(CMAKE_BUILD_EARLY_EXPANSION)
    return()
endif()
target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++20 -O2)
set_property(SOURCE ${ILL_GEN_SRCS} APPEND PROPERTY COMPILE_OPTIONS ${ILL_GEN_OPTIONS})
