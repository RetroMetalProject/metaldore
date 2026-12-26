// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
// VICE's UI port for RaspMetal's C64 (machine/vice_arch.c): the platform's screens are the UI; VICE's hooks
// are mostly empty
#ifndef RASPMETAL_UI_H
#define RASPMETAL_UI_H

#include "uiapi.h"

void ui_pause_emulation(int flag);
int ui_emulation_is_paused(void);

#endif
