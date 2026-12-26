// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
// VICE's mouse port for RaspMetal's C64 (machine/vice_arch.c): no mouse in the probe
#ifndef RASPMETAL_MOUSEDRV_H
#define RASPMETAL_MOUSEDRV_H

#include "types.h"
#include "mouse.h"

extern int mousedrv_resources_init(mouse_func_t *funcs);
extern int mousedrv_cmdline_options_init(void);
extern void mousedrv_init(void);
extern void mousedrv_mouse_changed(void);
extern int mousedrv_get_x(void);
extern int mousedrv_get_y(void);
extern unsigned long mousedrv_get_timestamp(void);

#endif
