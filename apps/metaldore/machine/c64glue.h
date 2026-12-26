// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
// Between VICE's platform half (vice_arch.c) and the C64 for components/emu_platform (c64.c)
#ifndef RASPMETAL_C64GLUE_H
#define RASPMETAL_C64GLUE_H

#include <stddef.h>
#include <stdint.h>

#define C64_SOUND_HZ 44100              // VICE's sound rate (mono)

struct video_canvas_s;

void c64_log(const char *format, ...);          // c64log.cpp: to the kernel's log, source "c64"
unsigned c64_micros(void);                      // c64log.cpp: Circle's microsecond clock
int c64_cycles_per_sec(void);                   // the machine's clock as VICE takes it
int c64_cycles_per_frame(void);
void c64_frame_done(struct video_canvas_s *canvas);     // VICE finished a frame: picture out, core back
void c64_sound(const int16_t *samples, size_t n);       // VICE's samples, as it makes them
void c64_set_color(int index, uint8_t r, uint8_t g, uint8_t b); // VICE's palette

#endif
