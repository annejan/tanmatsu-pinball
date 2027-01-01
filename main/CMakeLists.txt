# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-3.0-or-later
idf_component_register(
	SRCS
		"main.c"
	PRIV_REQUIRES
		esp_app_format
		fatfs
		nvs_flash
		badge-bsp
		pax-gfx
		pinball
		tpk_audio
		tpk_sdlog
		tpk_crashlog
		tpk_heartbeat
	INCLUDE_DIRS
		"."
)
if(PB_TEST)
	target_compile_definitions(${COMPONENT_LIB} PRIVATE PB_TEST=1)
endif()
if(PB_RELEASE)
	target_compile_definitions(${COMPONENT_LIB} PRIVATE PB_RELEASE=1)
endif()
