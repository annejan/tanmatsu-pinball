// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#pragma once

#include "gen/sound.h"

namespace sound {

Driver* create();
Module* decode(const uint8_t* data, size_t size);  // NULL: no module
bool    load(Driver* d, int slot, Module* m);      // the driver owns it then
void    unload(Driver* d, int slot);
void    render(Driver* d, int16_t* out, int frames);

}  // namespace sound
