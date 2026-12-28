# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-3.0-or-later
#
# The game on a PC without a window, and the tests.
#   cmake -S host -B build-host && make -C build-host -j2 && ctest --test-dir build-host
#   build-host/pbapp <data folder> <output folder> <script>       (the whole app)
#   build-host/pbhost <data folder> <output folder> <table> <seconds> [script] [option=value ...]

cmake_minimum_required(VERSION 3.24)
project(pbhost C CXX)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()
option(SANITIZE "Address and undefined behaviour sanitizers" OFF)
if(SANITIZE)
    add_compile_options(-fsanitize=address,undefined)
    add_link_options(-fsanitize=address,undefined)
endif()

include(${CMAKE_CURRENT_LIST_DIR}/../components/pinball/sources.cmake)
set(changed ${CMAKE_BINARY_DIR}/changed)
pb_make_changed_sources(${changed})

include(${CMAKE_CURRENT_LIST_DIR}/../components/libxmp/sources.cmake)
add_library(xmp STATIC ${XMP_SRCS})
target_include_directories(xmp PUBLIC ${XMP_DIR}/libxmp/include PRIVATE ${XMP_INCS})
target_compile_definitions(xmp PUBLIC LIBXMP_STATIC PRIVATE ${XMP_DEFS})
target_compile_options(xmp PRIVATE -w)
target_link_libraries(xmp PUBLIC m)

set(CMAKE_CXX_STANDARD 20)
include(${CMAKE_CURRENT_LIST_DIR}/../components/illusions/sources.cmake)
add_library(illusions STATIC ${ILL_SRCS})
target_include_directories(illusions PUBLIC ${ILL_DIR})
target_compile_definitions(illusions PRIVATE GO_CHECK)
target_compile_options(illusions PRIVATE -Wall -Wextra)
set_property(SOURCE ${ILL_GEN_SRCS} APPEND PROPERTY COMPILE_OPTIONS ${ILL_GEN_OPTIONS})

add_library(engine STATIC ${PB_ENGINE_SRCS} ${changed}/cpu.c)
target_link_libraries(engine PUBLIC xmp)
target_include_directories(engine PUBLIC ${PB_DIR}/engine ${changed})
set_property(SOURCE ${PB_ENGINE_SRCS} APPEND PROPERTY COMPILE_OPTIONS -Wall -Wextra)
set_property(SOURCE ${changed}/cpu.c APPEND PROPERTY COMPILE_OPTIONS -w)

add_executable(pbhost pbhost.c)
target_compile_options(pbhost PRIVATE -Wall -Wextra)
target_link_libraries(pbhost PRIVATE engine)

add_executable(illhost illhost.cpp)
target_compile_options(illhost PRIVATE -Wall -Wextra)
target_link_libraries(illhost PRIVATE illusions)

add_executable(pbapp host_app.c ${PB_APP_SRCS})
target_include_directories(pbapp PRIVATE ${PB_DIR}/port)
target_compile_options(pbapp PRIVATE -Wall -Wextra)
target_link_libraries(pbapp PRIVATE engine illusions)

enable_testing()
add_executable(cpudiff cpudiff.cpp oracle/Cpu.cpp ${changed}/cpu.c)
target_include_directories(cpudiff PRIVATE ${CMAKE_CURRENT_LIST_DIR} ${PB_DIR}/engine ${changed})
add_test(NAME cpu COMMAND cpudiff 3000000)

add_executable(selftest selftest.c ${PB_DIR}/port/pb_files.c ${PB_DIR}/port/pb_archive.c ${PB_DIR}/port/pb_bump.c)
target_include_directories(selftest PRIVATE ${PB_DIR}/port)
target_compile_options(selftest PRIVATE -Wall -Wextra)
target_link_libraries(selftest PRIVATE engine)
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/selftest-files)
add_test(NAME self COMMAND selftest ${CMAKE_CURRENT_BINARY_DIR}/selftest-files)
