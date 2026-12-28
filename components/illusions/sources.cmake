# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: MIT
#
# What is built, for the badge (CMakeLists.txt) and for a PC (host/). gen/ is
# made by tools/go2cpp/translate.sh.

set(ILL_DIR ${CMAKE_CURRENT_LIST_DIR})
file(GLOB ILL_GEN_SRCS CONFIGURE_DEPENDS ${ILL_DIR}/gen/*.cpp)
set(ILL_SRCS ${ILL_DIR}/engine.cpp ${ILL_DIR}/sound.cpp ${ILL_GEN_SRCS})
# Go lets a name go unused that C++ warns of.
set(ILL_GEN_OPTIONS -Wno-unused-variable -Wno-unused-parameter)
