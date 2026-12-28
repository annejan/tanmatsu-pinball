# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-3.0-or-later
#
# The PC for the tables, the app around it and the badge below it, as an
# ESP-IDF component. sources.cmake lists what a PC builds too.

include(${CMAKE_CURRENT_LIST_DIR}/sources.cmake)
set(changed ${CMAKE_CURRENT_BINARY_DIR}/changed)
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    # ESP-IDF reads this file twice; the first pass must make nothing.
    pb_make_changed_sources(${changed})
    set(PB_CHANGED_SRCS ${changed}/cpu.c)
endif()

idf_component_register(
    SRCS ${PB_ENGINE_SRCS} ${PB_CHANGED_SRCS} ${PB_APP_SRCS}
         port/pb_bump.c port/pb_input.c port/pb_tanmatsu.c port/usb_mouse.c
    INCLUDE_DIRS port
    PRIV_INCLUDE_DIRS engine ${changed}
    PRIV_REQUIRES esp_timer esp_pm badge-bsp libxmp illusions
                  tpk_display tpk_audio tpk_sdlog tpk_crashlog tpk_badge_hid tpk_profiler tpk_heartbeat
)
if(CMAKE_BUILD_EARLY_EXPANSION)
    return()
endif()

# Upstream's code is not ours to fix: no warnings for it.
set_property(SOURCE ${changed}/cpu.c APPEND PROPERTY COMPILE_OPTIONS -w)

if(PB_TEST)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE PB_TEST=1)
endif()
if(PB_RELEASE)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE PB_RELEASE=1)
endif()
