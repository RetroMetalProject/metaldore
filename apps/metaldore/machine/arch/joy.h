// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
// VICE's joystick port for RaspMetal's C64 (machine/vice_arch.c): the platform's pads, set each frame
#ifndef RASPMETAL_JOY_H
#define RASPMETAL_JOY_H

// VICE's host joystick devices (joyport/joystick.c, keyboard.c): only the keyboard's sets are named; the
// platform's pads go to the ports directly
#define JOYDEV_NONE    0
#define JOYDEV_NUMPAD  1
#define JOYDEV_KEYSET1 2
#define JOYDEV_KEYSET2 3

int joy_arch_init(void);

#endif
