// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
/*
 * VICE's video port for RaspMetal's C64 (machine/vice_arch.c): the canvas VICE draws into. The fields up to
 * video_draw_buffer_callback are the ones VICE's core reads; raster_skip and raster_lines are read by BMC64's
 * RASPI_COMPILE lines in raster/raster.c (1 and 0 here: no doubled rows).
 */
#ifndef RASPMETAL_VIDEOARCH_H
#define RASPMETAL_VIDEOARCH_H

#include "vice.h"

#include "palette.h"
#include "video.h"

struct video_canvas_s {
    unsigned int initialized;
    unsigned int created;
    struct video_render_config_s *videoconfig;
    struct draw_buffer_s *draw_buffer;
    struct viewport_s *viewport;
    struct geometry_s *geometry;
    struct palette_s *palette;
    unsigned int depth;
    float refreshrate;
    struct video_draw_buffer_callback_s *video_draw_buffer_callback;
    int raster_skip;
    int raster_lines;
};
typedef struct video_canvas_s video_canvas_t;

unsigned long vsyncarch_frequency(void);
unsigned long vsyncarch_gettime(void);
void vsyncarch_init(void);
void vsyncarch_postsync(void);
void vsyncarch_presync(void);
void vsyncarch_sleep(unsigned long delay);

palette_t *raspi_video_load_palette(int num_entries, char *name);
void main_exit(void);

#endif
