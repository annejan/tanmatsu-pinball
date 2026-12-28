# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-3.0-or-later
#
# What is built, for the badge (CMakeLists.txt) and for a PC (host/).
#
# fake86/cpu.c and cpu.h are unchanged copies from Spritetm/pbf-table
# (e49ed89, esp32/components/emu). They are not a submodule because that
# repository also has pictures and source text of the original game. The build
# changes a copy of them; each change stops the build when its text is not
# there. host/cpudiff.cpp compares the result with a second processor.

set(PB_DIR ${CMAKE_CURRENT_LIST_DIR})
set(PB_ENGINE_SRCS
    ${PB_DIR}/engine/pb_epic_sound.c
    ${PB_DIR}/engine/pb_machine.c
    ${PB_DIR}/engine/pb_music.c
    ${PB_DIR}/engine/pb_vga.c
    ${PB_DIR}/engine/pb_view.c
)

set(PB_APP_SRCS
    ${PB_DIR}/port/pb_app.c
    ${PB_DIR}/port/pb_archive.c
    ${PB_DIR}/port/pb_files.c
    ${PB_DIR}/port/pb_script.c
)

macro(pb_replace from to)
    string(FIND "${text}" "${from}" at)
    if(at EQUAL -1)
        message(FATAL_ERROR "sources.cmake: this text is not in ${name}: ${from}")
    endif()
    string(REPLACE "${from}" "${to}" text "${text}")
endmacro()

function(pb_make_changed_sources out)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${PB_DIR}/fake86/cpu.c ${PB_DIR}/fake86/cpu.h)

    set(name cpu.h)
    file(READ ${PB_DIR}/fake86/cpu.h text)
    # 16 bits came back as 8.
    pb_replace("extern uint8_t portin16" "extern uint16_t portin16")
    file(CONFIGURE OUTPUT ${out}/cpu.h CONTENT "${text}" @ONLY)

    set(name cpu.c)
    file(READ ${PB_DIR}/fake86/cpu.c text)
    include(${PB_DIR}/cpu_changes.cmake)
    file(CONFIGURE OUTPUT ${out}/cpu.c CONTENT "${text}" @ONLY)
endfunction()
