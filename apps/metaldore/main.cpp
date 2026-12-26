// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
// c64: the Commodore 64 on components/emu_platform (machine/c64.c), VICE 3.3 from BMC64's tree
#include <circle/startup.h>

#include "emu_platform.h"

extern "C" const emu_machine_t C64_MACHINE;

int main (void)
{
	if (emu_platform_run (&C64_MACHINE) == 1)
	{
		reboot ();
		return EXIT_REBOOT;
	}
	halt ();
	return EXIT_HALT;
}
