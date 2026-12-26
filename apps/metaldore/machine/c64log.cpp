// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
// machine/c64glue.h's log and clock, from Circle (C++) for the C glue
#include <circle/logger.h>
#include <circle/timer.h>
#include <stdarg.h>

extern "C" void c64_log (const char *pFormat, ...)
{
	va_list Args;
	va_start (Args, pFormat);
	CLogger::Get ()->WriteV ("c64", LogNotice, pFormat, Args);
	va_end (Args);
}

extern "C" unsigned c64_micros (void)
{
	return CTimer::GetClockTicks ();
}
