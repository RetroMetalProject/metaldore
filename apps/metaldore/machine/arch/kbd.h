// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
// VICE's keyboard port for RaspMetal's C64 (machine/vice_arch.c): the keys go to the C64's matrix directly
// (machine/c64.c), so VICE's keymaps are not used
#ifndef RASPMETAL_KBD_H
#define RASPMETAL_KBD_H

extern void kbd_arch_init(void);
extern int kbd_arch_get_host_mapping(void);
extern signed long kbd_arch_keyname_to_keynum(char *keyname);
extern const char *kbd_arch_keynum_to_keyname(signed long keynum);
extern void kbd_initialize_numpad_joykeys(int *joykeys);

#define KBD_PORT_PREFIX "rpi"

#endif
