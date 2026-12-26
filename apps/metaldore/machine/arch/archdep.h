// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
/*
 * VICE's platform header for RaspMetal's C64: the constants every VICE port defines (archapi.h's private part),
 * for newlib on circle-stdlib, paths as FatFs's ('/', one card). machine/vice_arch.c has the functions.
 */
#ifndef RASPMETAL_ARCHDEP_H
#define RASPMETAL_ARCHDEP_H

#include <dirent.h>
#include <sys/types.h>
#include <unistd.h>

#define VICE_ARCHAPI_PRIVATE_API
#include "archapi.h"
#include "sound.h"

#define FSDEVICE_DEFAULT_DIR "."
#define FSDEV_DIR_SEP_STR "/"
#define FSDEV_DIR_SEP_CHR '/'
#define FSDEV_EXT_SEP_STR "."
#define FSDEV_EXT_SEP_CHR '.'

#define ARCHDEP_FINDPATH_SEPARATOR_CHAR ':'
#define ARCHDEP_FINDPATH_SEPARATOR_STRING ":"

#define MODE_READ "r"
#define MODE_READ_TEXT "r"
#define MODE_READ_WRITE "r+"
#define MODE_WRITE "w"
#define MODE_WRITE_TEXT "w"
#define MODE_APPEND "a"
#define MODE_APPEND_READ_WRITE "a+"

#define ARCHDEP_PRINTER_DEFAULT_DEV1 "print.dump"
#define ARCHDEP_PRINTER_DEFAULT_DEV2 "print2.dump"
#define ARCHDEP_PRINTER_DEFAULT_DEV3 "print3.dump"

// No double size or double scan: the platform scales the picture
#define ARCHDEP_VICII_DSIZE 0
#define ARCHDEP_VICII_DSCAN 0
#define ARCHDEP_VICII_HWSCALE 0
#define ARCHDEP_VDC_DSIZE 0
#define ARCHDEP_VDC_DSCAN 0
#define ARCHDEP_VDC_HWSCALE 0
#define ARCHDEP_VIC_DSIZE 0
#define ARCHDEP_VIC_DSCAN 0
#define ARCHDEP_VIC_HWSCALE 0
#define ARCHDEP_CRTC_DSIZE 0
#define ARCHDEP_CRTC_DSCAN 0
#define ARCHDEP_CRTC_HWSCALE 0
#define ARCHDEP_TED_DSIZE 0
#define ARCHDEP_TED_DSCAN 0
#define ARCHDEP_TED_HWSCALE 0

#define ARCHDEP_VICII_DBUF 0
#define ARCHDEP_VDC_DBUF 0
#define ARCHDEP_VIC_DBUF 0
#define ARCHDEP_CRTC_DBUF 0
#define ARCHDEP_TED_DBUF 0

#define ARCHDEP_RS232_DEV1 "rs232.dump"
#define ARCHDEP_RS232_DEV2 "rs232-2.dump"
#define ARCHDEP_RS232_DEV3 "rs232-3.dump"
#define ARCHDEP_RS232_DEV4 "rs232-4.dump"

#define ARCHDEP_MIDI_IN_DEV "midi"
#define ARCHDEP_MIDI_OUT_DEV "midi"

#define ARCHDEP_RAWDRIVE_DEFAULT "fd0"

#define ARCHDEP_R_OK R_OK
#define ARCHDEP_W_OK W_OK
#define ARCHDEP_X_OK X_OK
#define ARCHDEP_F_OK F_OK

#define ARCHDEP_LINE_DELIMITER "\n"
#define ARCHDEP_ETHERNET_DEFAULT_DEVICE "eth0"
#define ARCHDEP_SOUND_FRAGMENT_SIZE 1
#define ARCHDEP_KEYBOARD_SYM_NONE 0

extern const char *archdep_home_path(void);
extern const char *archdep_pref_path;

#define LIBDIR VICEDIR
#define DOCDIR LIBDIR "/doc"
#define VICEUSERDIR ".vice"

#define ARCHDEP_MAKE_SO_NAME_VERSION(n, v) MAKE_SO_NAME_VERSION_PROTO(n, v)
#define ARCHDEP_SOCKET_ERROR errno
#define ARCHDEP_SOUND_OUTPUT_MODE SOUND_OUTPUT_SYSTEM
#define STATIC_PROTOTYPE static

int kbd_arch_get_host_mapping(void);

#endif
