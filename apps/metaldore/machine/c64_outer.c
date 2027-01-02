/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Copyright (c) 2026 David Crespo Tascón */
/*
 * METALDORE's outer screen with the C64 (emu_outer.h). Its keys as the guide's CONTROLS. Its
 * decoration: the C64 Mini's five stripes, red, orange, yellow, green and light blue.
 */
#include <stdio.h>
#include <sys/stat.h>
#include "emu_outer.h"
#include "../version.h"

static const char *const s_Exts[] = {".prg", ".d64", ".t64", ".g64", ".crt", ".tap", ".p00", 0};

static const emu_control_t s_Keyboard[] = {
	{"The keys", "the C64's, by position"}, {"Esc", "RUN/STOP"}, {"Tab", "CTRL"}, {"Ctrl", "C="},
	{"Backspace", "INST/DEL"}, {"Home", "CLR/HOME"}, {"Left, Up", "the cursor keys shifted"},
	{"F11", "the OSD"}, {"F12", "this menu"}, {"F12 held 2 s", "the launcher"}, {0, 0}};
static const emu_control_t s_Pads[] = {
	{"D-pad, left stick", "joystick"}, {"South, West", "fire"}, {"First pad", "port 2"}, {"Second pad", "port 1"},
	{"JOYSTICK SWAP", "the other way round"},
	{"Home", "this menu"}, {"Select + Start held", "the launcher"}, {0, 0}};
static const emu_controls_page_t s_Controls[] = {{"KEYBOARD", s_Keyboard}, {"PADS", s_Pads}};

// The ROMs are the user's (Commodore's, not in the release): without them GAMES shows this notice,
// and the folder is made for them. VICE's names, as machine/vice_arch.c looks for them (dos1541 optional)
static const char *const s_Roms[] = {"kernal", "basic", "chargen", "d1541II", 0};
static const emu_notice_t s_NoRoms = {
	"NO C64 ROMS",
	"With a network they download by themselves: see NETWORK.",
	"Or put kernal, basic, chargen and d1541II in C64/ROMS",
	"From a PC, or over the network (NETWORK)."};

static const emu_notice_t *missing(void)
{
	mkdir("/C64", 0777);		/* made when missing; refused when there */
	mkdir("/C64/ROMS", 0777);
	for (int i = 0; s_Roms[i] != 0; i++) {
		char path[32];
		snprintf(path, sizeof path, "/C64/ROMS/%s", s_Roms[i]);
		FILE *f = fopen(path, "rb");
		if (f == 0) return &s_NoRoms;
		fclose(f);
	}
	return 0;
}

// METALDORE: the Commodore machines BMC64 covers, the C64 first; published on GitHub with a
// version
const emu_outer_t c64_outer = {
	"METALDORE",
	{RMLOOK_DECO_VERTICAL, 5, {RMLOOK_RGB (0xE3, 0x1E, 0x24), RMLOOK_RGB (0xF5, 0x9A, 0x1C), RMLOOK_RGB (0xF8, 0xE0, 0x1C),
				   RMLOOK_RGB (0x8C, 0xC6, 0x3F), RMLOOK_RGB (0x4A, 0xA0, 0xE0)}},
	1, {{"GAMES", s_Exts, "C64", "No games here."}},
	{"Commodore machines for the Raspberry Pi: the Commodore 64",
	 "Built on Circle (Rene Stange), circle-stdlib (Stephan M\xFChlstrasser) and Mbed TLS; VICE 3.3 (the VICE team) as BMC64 "
	 "carries it (Randy Rossi).",
	 "Put your games in the C64/ folder, the ROMs in C64/ROMS/. Not affiliated with Commodore.", 0},
	2, s_Controls,
	"MetalDore", METALDORE_VERSION, "https://github.com/RetroMetalProject/metaldore", missing, 0, 0, "metaldore"};
