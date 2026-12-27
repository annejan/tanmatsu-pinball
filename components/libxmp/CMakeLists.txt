# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: CC0-1.0
include(${CMAKE_CURRENT_LIST_DIR}/sources.cmake)
idf_component_register(SRCS ${XMP_SRCS} INCLUDE_DIRS libxmp/include PRIV_INCLUDE_DIRS ${XMP_INCS})
target_compile_definitions(${COMPONENT_LIB} PUBLIC LIBXMP_STATIC PRIVATE ${XMP_DEFS})
target_compile_options(${COMPONENT_LIB} PRIVATE -O2 -Wno-all -Wno-extra -Werror=frame-larger-than=4096)
