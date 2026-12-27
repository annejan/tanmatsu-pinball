# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: CC0-1.0
#
# libxmp 4.7.4 with one module format (xmp_formats.c): the .PSM files of Epic
# Pinball. For the badge (CMakeLists.txt) and the PC (../../host).
set(XMP_DIR ${CMAKE_CURRENT_LIST_DIR})
if(NOT EXISTS ${XMP_DIR}/libxmp/src/player.c)
    message(FATAL_ERROR "No libxmp: git submodule update --init")
endif()
set(XMP_SRCS ${XMP_DIR}/xmp_formats.c)
foreach(name virtual period player read_event dataio misc md5 lfo scan control far_extras flt_extras med_extras
             filter effects flow mixer mix_all rng load_helpers hio hmn_extras extras smix path filetype memio
             tempfile mix_paula win32
             loaders/common loaders/iff loaders/itsex loaders/sample loaders/voltable loaders/masi_load
             loaders/vorbis)
    list(APPEND XMP_SRCS ${XMP_DIR}/libxmp/src/${name}.c)
endforeach()
# Its loader takes the checksum of the file through 16 KB on the stack: as much
# as the whole stack of the game's task on the badge. The build takes a copy with 1 KB.
file(READ ${XMP_DIR}/libxmp/src/load.c XMP_LOAD)
string(REPLACE "#define BUFLEN 16384" "#define BUFLEN 1024" XMP_LOAD_SMALL "${XMP_LOAD}")
if(XMP_LOAD_SMALL STREQUAL XMP_LOAD)
    message(FATAL_ERROR "libxmp/src/load.c has another buffer now: look at set_md5sum()")
endif()
file(CONFIGURE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/xmp_load.c CONTENT "${XMP_LOAD_SMALL}" @ONLY)
list(APPEND XMP_SRCS ${CMAKE_CURRENT_BINARY_DIR}/xmp_load.c)
set(XMP_DEFS LIBXMP_NO_PROWIZARD LIBXMP_NO_DEPACKERS HAVE_POWF)
set(XMP_INCS ${XMP_DIR}/libxmp/src ${XMP_DIR}/libxmp/src/loaders)
