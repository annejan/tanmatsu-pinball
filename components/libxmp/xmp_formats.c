// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// In place of libxmp's src/format.c: only the format of Epic Pinball's music.
#include "format.h"

const struct format_loader *const format_loaders[NUM_FORMATS + 2] = {
	&libxmp_loader_masi,
	NULL
};

const char *const *format_list(void)
{
	static const char *const none[] = { NULL };
	return none;
}
