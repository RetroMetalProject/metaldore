// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
/*
 * The Commodore 64 for components/emu_platform (the probe): VICE
 * 3.3's cycle-exact C64 (x64sc) from BMC64's tree (third_party/vice) behind an emu_machine_t.
 *
 * VICE's main loop never returns, so it runs on a stack of its own (machine/cothread.h): frame() switches to it,
 * and VICE switches back at the end of each of its frames (vsyncarch_postsync, machine/vice_arch.c), its picture
 * copied into the platform's frame there. VICE starts with the first game; the ROMs are the user's, in C64/ROMS.
 *
 * The picture: VICE's 8-bit draw buffer (the 16 colours' numbers), its middle 352 pixels of the 384 of a PAL
 * screen with VICE's normal borders, and its 272 lines, into the platform's 8-bit frame; the palette as VICE
 * gives it (pepto's PAL, machine/vice_arch.c). The sound: VICE's mono at 44.1 kHz, doubled into stereo frames.
 * The keys: the C64's matrix set from the keyboard's state each frame, positionally (the guide's CONTROLS);
 * the pads: the first on joystick port 2, the second on port 1, the other way round with JOYSTICK SWAP.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vice.h"
#include "attach.h"
#include "autostart.h"
#include "cartridge.h"
#include "interrupt.h"
#include "joyport/joystick.h"
#include "keyboard.h"
#include "machine.h"
#include "maincpu.h"
#include "resources.h"
#include "tape.h"
#include "video.h"
#include "palette.h"
#include "videoarch.h"
#include "viewport.h"

#include "emu_platform.h"
#include "emu_outer.h"
#include "c64glue.h"
#include "cothread.h"

extern const emu_outer_t c64_outer;     // c64_outer.c
extern int main_program(int argc, char **argv);

static const char *const EXTS[] = { ".prg", ".d64", ".t64", ".g64", ".crt", ".tap", ".p00", NULL };

#define C64_W     352                   // the frame: the middle 352 of 384 pixels (16 of each side border off)
#define C64_H     272                   // VICE's PAL screen with normal borders
#define C64_PITCH C64_W

/* ---------------------------------------------------------------- VICE on its own stack */

enum { VICE_IDLE, VICE_STARTING, VICE_RUNNING, VICE_FAILED };
static int s_vice = VICE_IDLE;
static cothread_t s_platform_co, s_vice_co;
#define VICE_STACK (1024 * 1024)       // on the heap, not in the kernel area
static uint8_t *s_vice_stack;

static bool s_loaded;
static unsigned s_frames;               // VICE's frames since it started
static unsigned s_frame_us, s_frame_max_us;
static unsigned s_warp_frames;          // VICE frames run beyond one a frame, in warp

static void vice_main(void *arg)
{
    (void)arg;
    static char *argv[] = {
        "x64sc", "-pal",
        "-sounddev", "raspi",           // vice_arch.c's circle_sound_*
        "-soundsync", "2",              // exact: every sample VICE makes, none padded or dropped
        "-refresh", "1",                // every frame drawn
        "-residsamp", "1",              // reSID interpolating: BMC64's resampling needs tables made on other cores
        "-autostartprgmode", "1",       // a PRG put into memory
        "-autostart-handle-tde",        // a disk's first file through VICE's virtual drive (seconds, not a minute),
        "-virtualdev",                  //   the true drive back on for the game's own loader
        "+VICIIvcache",                 // as BMC64
        NULL};
    const int argc = (int)(sizeof argv / sizeof argv[0]) - 1;
    c64_log("VICE starting");
    const int result = main_program(argc, argv);    // returns only if VICE could not start
    c64_log("VICE stopped (%d): the ROMs in C64/ROMS?", result);
    s_vice = VICE_FAILED;
    for (;;) {
        cothread_switch(&s_vice_co, &s_platform_co);
    }
}

static bool vice_start(void)
{
    if (s_vice == VICE_IDLE) {
        s_vice_stack = malloc(VICE_STACK);
        if (s_vice_stack == NULL) {
            s_vice = VICE_FAILED;
            return false;
        }
        s_vice = VICE_STARTING;
        cothread_init(&s_vice_co, s_vice_stack, VICE_STACK, vice_main, NULL);
        const unsigned t0 = c64_micros();
        cothread_switch(&s_platform_co, &s_vice_co);    // back at VICE's first frame, or its failure
        c64_log("VICE up in %u ms (%s)", (c64_micros() - t0) / 1000, s_vice == VICE_RUNNING ? "running" : "failed");
    }
    return s_vice == VICE_RUNNING;
}

/* ---------------------------------------------------------------- the picture */

static uint32_t s_rgb[16];
static const struct palette_s *s_palette;      // the palette s_rgb holds

void c64_set_color(int index, uint8_t r, uint8_t g, uint8_t b)
{
    if (index >= 0 && index < 16) {
        s_rgb[index] = (uint32_t)r << 16 | (uint32_t)g << 8 | b;
    }
}

// VICE keeps a palette set before its canvas is made without telling the port (video_canvas_palette_set), so
// the canvas's palette is read at each frame's end when it changed, and the platform's colours rebuilt
static unsigned s_nonzero;              // the probe: the draw buffer's non-zero pixels in the last frame copied

static void take_palette(struct video_canvas_s *c)
{
    static bool asked;
    if (c->palette == NULL && !asked) {
        asked = true;
        video_color_update_palette(c);  // VICE's palette (raspi_video_load_palette), now the canvas is made
        c64_log("palette asked: %s", c->palette != NULL ? "set" : "still none");
    }
    const palette_t *p = c->palette;
    if (p == NULL || p == s_palette) {
        return;
    }
    s_palette = p;
    uint8_t bytes[256];
    for (unsigned i = 0; i < 256; i++) {
        if (i < p->num_entries && i < 16) {
            c64_set_color((int)i, p->entries[i].red, p->entries[i].green, p->entries[i].blue);
        }
        bytes[i] = (uint8_t)i;
    }
    video_update_colors(bytes, 256);
    c64_log("palette: %u colours, 6 is %06x", p->num_entries, (unsigned)s_rgb[6]);
}

static void log_geometry(struct video_canvas_s *c)
{
    const geometry_t *g = c->geometry;
    const draw_buffer_t *d = c->draw_buffer;
    c64_log("screen %ux%u, gfx %ux%u at %u,%u, lines %u to %u, extra border %u/%u; buffer %ux%u pitch %u",
            g->screen_size.width, g->screen_size.height, g->gfx_size.width, g->gfx_size.height,
            g->gfx_position.x, g->gfx_position.y, g->first_displayed_line, g->last_displayed_line,
            g->extra_offscreen_border_left, g->extra_offscreen_border_right,
            d->draw_buffer_width, d->draw_buffer_height, d->draw_buffer_pitch);
}

static void copy_picture(struct video_canvas_s *c)
{
    uint8_t *dst = emu_framebuffer();
    const draw_buffer_t *d = c->draw_buffer;
    const geometry_t *g = c->geometry;
    if (d == NULL || d->draw_buffer == NULL) {
        memset(dst, 0, C64_PITCH * C64_H);
        return;
    }
    s_nonzero = 0;
    static unsigned hist[256], logged;
    for (unsigned i = 0; i < d->draw_buffer_pitch * d->draw_buffer_height; i++) {
        s_nonzero += d->draw_buffer[i] != 0;
        hist[d->draw_buffer[i]]++;
    }
    if (++logged == 300) {               // the probe: the byte values VICE draws, once, 6 s in
        char line[256];
        int k = 0;
        for (unsigned v = 0; v < 256 && k < 220; v++) {
            if (hist[v] != 0) {
                k += snprintf(line + k, sizeof line - k, " %02x:%u", v, hist[v] / 300);
            }
        }
        c64_log("draw buffer values:%s", line);
    }
    const unsigned sw = g->screen_size.width;
    const unsigned x0 = g->extra_offscreen_border_left + (sw > C64_W ? (sw - C64_W) / 2 : 0);
    for (unsigned y = 0; y < C64_H; y++) {
        const unsigned sy = g->first_displayed_line + y;
        if (sy < d->draw_buffer_height && x0 + C64_W <= d->draw_buffer_width) {
            memcpy(dst + y * C64_PITCH, d->draw_buffer + sy * d->draw_buffer_pitch + x0, C64_W);
        } else {
            memset(dst + y * C64_PITCH, 0, C64_W);
        }
    }
}

/* ---------------------------------------------------------------- the sound */

#define SND_MAX 4096                    // stereo frames: a frame's 880 with room
static int16_t s_snd[2 * SND_MAX];
static int s_snd_n;

void c64_sound(const int16_t *samples, size_t n)
{
    for (size_t i = 0; i < n && s_snd_n < SND_MAX; i++, s_snd_n++) {
        s_snd[2 * s_snd_n] = s_snd[2 * s_snd_n + 1] = samples[i];
    }
}

/* ---------------------------------------------------------------- VICE's frame ends here */

int c64_cycles_per_sec(void)
{
    return 982800;                      // PAL at 50 Hz exactly (19656 cycles a frame), as BMC64 on HDMI
}

int c64_cycles_per_frame(void)
{
    return 19656;
}

void c64_frame_done(struct video_canvas_s *canvas)
{
    s_frames++;
    if (s_vice == VICE_STARTING) {
        s_vice = VICE_RUNNING;
        if (canvas != NULL) {
            log_geometry(canvas);
        }
    }
    if (canvas != NULL) {
        take_palette(canvas);
        if (emu_frame_shown()) {
            copy_picture(canvas);
        }
    }
    cothread_switch(&s_vice_co, &s_platform_co);
}

/* ---------------------------------------------------------------- the keyboard: the C64's matrix */

// A key: its HID usage, the C64's row and column, and whether the C64's left shift goes with it
typedef struct { uint8_t usage, row, col, shift; } c64_key_t;

static const c64_key_t KEYS[] = {
    {0x04, 1, 2, 0}, {0x05, 3, 4, 0}, {0x06, 2, 4, 0}, {0x07, 2, 2, 0}, {0x08, 1, 6, 0}, {0x09, 2, 5, 0},   // A-F
    {0x0A, 3, 2, 0}, {0x0B, 3, 5, 0}, {0x0C, 4, 1, 0}, {0x0D, 4, 2, 0}, {0x0E, 4, 5, 0}, {0x0F, 5, 2, 0},   // G-L
    {0x10, 4, 4, 0}, {0x11, 4, 7, 0}, {0x12, 4, 6, 0}, {0x13, 5, 1, 0}, {0x14, 7, 6, 0}, {0x15, 2, 1, 0},   // M-R
    {0x16, 1, 5, 0}, {0x17, 2, 6, 0}, {0x18, 3, 6, 0}, {0x19, 3, 7, 0}, {0x1A, 1, 1, 0}, {0x1B, 2, 7, 0},   // S-X
    {0x1C, 3, 1, 0}, {0x1D, 1, 4, 0},                                                                       // Y, Z
    {0x1E, 7, 0, 0}, {0x1F, 7, 3, 0}, {0x20, 1, 0, 0}, {0x21, 1, 3, 0}, {0x22, 2, 0, 0}, {0x23, 2, 3, 0},   // 1-6
    {0x24, 3, 0, 0}, {0x25, 3, 3, 0}, {0x26, 4, 0, 0}, {0x27, 4, 3, 0},                                     // 7-0
    {0x28, 0, 1, 0},                    // Enter: RETURN
    {0x29, 7, 7, 0},                    // Esc: RUN/STOP
    {0x2A, 0, 0, 0},                    // Backspace: INST/DEL
    {0x2B, 7, 2, 0},                    // Tab: CTRL
    {0x2C, 7, 4, 0},                    // Space
    {0x2D, 5, 0, 0},                    // - : +
    {0x2E, 5, 3, 0},                    // = : -
    {0x2F, 5, 6, 0},                    // [ : @
    {0x30, 6, 1, 0},                    // ] : *
    {0x31, 6, 6, 0},                    // \ : up arrow
    {0x33, 5, 5, 0},                    // ; : colon
    {0x34, 6, 2, 0},                    // ' : semicolon
    {0x32, 6, 5, 0},                    // # (ISO) : =
    {0x35, 7, 1, 0},                    // ` : left arrow
    {0x36, 5, 7, 0},                    // ,
    {0x37, 5, 4, 0},                    // .
    {0x38, 6, 7, 0},                    // /
    {0x3A, 0, 4, 0}, {0x3B, 0, 4, 1},   // F1, F2
    {0x3C, 0, 5, 0}, {0x3D, 0, 5, 1},   // F3, F4
    {0x3E, 0, 6, 0}, {0x3F, 0, 6, 1},   // F5, F6
    {0x40, 0, 3, 0}, {0x41, 0, 3, 1},   // F7, F8
    {0x49, 6, 0, 0},                    // Insert: pound
    {0x4A, 6, 3, 0},                    // Home: CLR/HOME
    {0x4C, 0, 0, 0},                    // Delete: INST/DEL
    {0x4F, 0, 2, 0}, {0x50, 0, 2, 1},   // Right, Left: CRSR right, shifted
    {0x51, 0, 7, 0}, {0x52, 0, 7, 1},   // Down, Up: CRSR down, shifted
    {0xE0, 7, 5, 0}, {0xE4, 7, 5, 0},   // Ctrl: C=
    {0xE1, 1, 7, 0},                    // left shift
    {0xE5, 6, 4, 0},                    // right shift
};

static uint8_t s_matrix[8];             // the rows as VICE has them

static void apply_keys(void)
{
    uint8_t held[32], pressed[32];
    emu_key_usages(held, pressed);
    uint8_t m[8] = {0};
    for (size_t i = 0; i < sizeof KEYS / sizeof KEYS[0]; i++) {
        const c64_key_t *k = &KEYS[i];
        if (held[k->usage >> 3] & (1u << (k->usage & 7))) {
            m[k->row] |= (uint8_t)(1u << k->col);
            if (k->shift) {
                m[1] |= 0x80;           // left shift
            }
        }
    }
    for (int row = 0; row < 8; row++) {
        const uint8_t changed = m[row] ^ s_matrix[row];
        for (int col = 0; changed && col < 8; col++) {
            if (changed & (1u << col)) {
                keyboard_set_keyarr(row, col, (m[row] >> col) & 1);
            }
        }
        s_matrix[row] = m[row];
    }
}

static uint8_t joy_bits(uint8_t pad)
{
    return (uint8_t)((pad & EMU_PAD_UP ? 1 : 0) | (pad & EMU_PAD_DOWN ? 2 : 0) | (pad & EMU_PAD_LEFT ? 4 : 0) |
                     (pad & EMU_PAD_RIGHT ? 8 : 0) | (pad & (EMU_PAD_A | EMU_PAD_B) ? 16 : 0));
}

/* ---------------------------------------------------------------- the machine */

static const char *palette_label(int palette)
{
    (void)palette;
    return "PEPTO";
}

static uint32_t color_rgb(uint8_t v, int palette)
{
    (void)palette;
    return s_rgb[v & 15];
}

static cvbsfb_yuv_t color(uint8_t v, int palette)
{
    (void)palette;
    const uint32_t c = s_rgb[v & 15];
    const float r = ((c >> 16) & 0xFF) / 255.0f, g = ((c >> 8) & 0xFF) / 255.0f, b = (c & 0xFF) / 255.0f;
    const float y = 0.299f * r + 0.587f * g + 0.114f * b;
    return (cvbsfb_yuv_t){y, 0.493f * (b - y), 0.877f * (r - y)};
}

static esp_err_t load(const char *name, uint8_t *rom, size_t size)
{
    (void)name;
    (void)rom;
    (void)size;
    return ESP_ERR_NOT_SUPPORTED;       // every game by its path (load_path)
}

// The game by its card path: VICE's autostart (a disk or tape attached and LOAD typed, a PRG put into memory,
// a cartridge attached), as VICE's own -autostart
static esp_err_t load_path(const char *name, const char *path, const char *ext)
{
    (void)ext;
    if (!vice_start()) {
        c64_log("no C64: VICE did not start (the ROMs in C64/ROMS: kernal, basic, chargen, d1541II)");
        return ESP_FAIL;
    }
    char full[512];
    snprintf(full, sizeof full, "%s%s", path[0] == '/' ? "" : "/", path);
    if (autostart_autodetect(full, NULL, 0, AUTOSTART_MODE_RUN) < 0) {
        c64_log("autostart refused %s", full);
        return ESP_FAIL;
    }
    c64_log("autostart %s (%s)", full, name);
    s_loaded = true;
    s_frame_max_us = 0;
    return ESP_OK;
}

static void unload(void)
{
    if (s_vice == VICE_RUNNING) {
        cartridge_detach_image(-1);
        file_system_detach_disk(8);
        tape_image_detach(1);
        machine_trigger_reset(MACHINE_RESET_MODE_HARD);
    }
    memset(s_matrix, 0, sizeof s_matrix);
    keyboard_clear_keymatrix();
    s_loaded = false;
}

static bool pal(void)
{
    return true;
}

static int mapper(void)
{
    return -1;
}

/* ---------------------------------------------------------------- the machine's rows */

// JOYSTICK SWAP: most games read port 2, some port 1; the pads change ports. In INPUT
// and the menu, each game its own (the platform keeps it in C64/games.txt)
static int s_swap;

static const char *swap_label(int value)
{
    return value ? "1 " "\x7f" " 2" : "NO"; // 0x7F: rmui's U+2194 (RMUI_SWAP); spaced
}

static const char *swap_set(int value)
{
    s_swap = value;
    return NULL;
}

static const emu_setting_t s_rows[] = {{"JOYSTICK SWAP", 2, 0, swap_label, swap_set, EMU_ROW_INPUT | EMU_ROW_PER_GAME}};

static void frame(const uint8_t pads[EMU_PADS])
{
    s_snd_n = 0;
    if (s_vice != VICE_RUNNING) {
        memset(emu_framebuffer(), 0, C64_PITCH * C64_H);
        return;
    }
    apply_keys();
    joystick_set_value_absolute(s_swap ? 1 : 2, joy_bits(pads[0]));
    joystick_set_value_absolute(s_swap ? 2 : 1, joy_bits(pads[1]));
    const unsigned t0 = c64_micros();
    cothread_switch(&s_platform_co, &s_vice_co);       // one VICE frame
    s_frame_us = c64_micros() - t0;
    // VICE's warp (autostart turns it on while a disk loads): more of its frames in this one while another still
    // fits in 15 ms of the 20, the picture the last one's and no sound (VICE makes none in warp)
    int warp = 0;
    if (resources_get_int("WarpMode", &warp) == 0 && warp) {
        while (c64_micros() - t0 + s_frame_us < 15000 && s_vice == VICE_RUNNING) {
            cothread_switch(&s_platform_co, &s_vice_co);
            s_warp_frames++;
        }
    }
    if (s_frame_us > s_frame_max_us) {
        s_frame_max_us = s_frame_us;
    }
}

static const int16_t *samples(int *n)
{
    *n = 0;
    return NULL;
}

static const int16_t *samples_stereo(int *n)
{
    *n = s_snd_n;
    return s_snd;
}

static void reset(void)
{
    if (s_vice == VICE_RUNNING) {
        machine_trigger_reset(MACHINE_RESET_MODE_SOFT);
    }
}

static int screen_width(void)
{
    return C64_W;
}

// A PAL C64's pixel on a TV: its 7.88 MHz dot clock against PAL's square 7.375 MHz, about 15:16
static void pixel_shape(int width, int *num, int *den)
{
    (void)width;
    *num = 15;
    *den = 16;
}

static int menu_caps(void)
{
    return EMU_CAP_STATES;              // VICE's snapshots
}

/* ---------------------------------------------------------------- states: VICE's snapshots */

// A state is a VICE snapshot: the C64 and the drive, no ROMs, no disk or tape (they stay on the card; the tape's
// position is kept). It is written and read between two of the C64's instructions, as VICE's own interfaces do: a trap
// asked of the CPU, VICE resumed, the trap does the work and hands the core straight back; the next frame() resumes VICE
// inside it. Our own module goes last, naming the C64 that wrote it: x64's and x64sc's VIC-II modules share a name and a
// version, not a layout, and a card moves between a Pi 3 and a Pi 4
#ifndef C64_CORE
#define C64_CORE "x64sc"
#endif
#define SNAP_NAME_LEN 16                // VICE's module header: the name, padded; major, minor; the size (LE, header included)
#define SNAP_OURS (SNAP_NAME_LEN + 1 + 1 + 4 + SNAP_NAME_LEN)
static const char SNAP_MODULE[] = "RASPMETAL";

static char s_snap_path[512];
static bool s_snap_write, s_snap_done, s_snap_cancel;
static int s_snap_result;

static void snapshot_trap(uint16_t addr, void *data)
{
    (void)addr;
    (void)data;
    if (s_snap_cancel) {                // given up on (snapshot_run): nothing
        s_snap_cancel = false;
        return;
    }
    s_snap_result = s_snap_write ? machine_write_snapshot(s_snap_path, 0, 0, 0) : machine_read_snapshot(s_snap_path, 0);
    s_snap_done = true;
    cothread_switch(&s_vice_co, &s_platform_co);
}

static int snapshot_run(const char *path, bool write)
{
    if (s_vice != VICE_RUNNING || !s_loaded) {
        return -1;
    }
    snprintf(s_snap_path, sizeof s_snap_path, "%s%s", path[0] == '/' ? "" : "/", path);
    s_snap_write = write;
    s_snap_done = s_snap_cancel = false;
    s_snap_result = -1;
    interrupt_maincpu_trigger_trap(snapshot_trap, NULL);
    for (int i = 0; i < 50 && !s_snap_done && s_vice == VICE_RUNNING; i++) {
        cothread_switch(&s_platform_co, &s_vice_co);   // to the trap: the next instruction, within a frame
    }
    if (!s_snap_done) {
        s_snap_cancel = true;
        c64_log("state: VICE never reached the trap");
        return -1;
    }
    return s_snap_result;
}

static void snap_ours(uint8_t out[SNAP_OURS])
{
    memset(out, 0, SNAP_OURS);
    memcpy(out, SNAP_MODULE, sizeof SNAP_MODULE - 1);
    out[SNAP_NAME_LEN] = 1;             // major
    out[SNAP_NAME_LEN + 2] = SNAP_OURS;  // size, little-endian
    memcpy(out + SNAP_NAME_LEN + 6, C64_CORE, sizeof C64_CORE - 1);
}

// VICE writes and reads a snapshot by its file's name: one of ours between it and the platform's file
#define SNAP_FILE "C64/state.tmp"

static int state_write(void)
{
    const unsigned t0 = c64_micros();
    if (snapshot_run(SNAP_FILE, true) != 0) {
        remove(SNAP_FILE);
        c64_log("state not saved: %s", s_snap_path);
        return -1;
    }
    uint8_t ours[SNAP_OURS];
    snap_ours(ours);
    FILE *f = fopen(s_snap_path, "ab");
    bool ok = f != NULL && fwrite(ours, 1, SNAP_OURS, f) == SNAP_OURS;
    if (f != NULL) {
        ok = fclose(f) == 0 && ok;
    }
    ok = ok && emu_state_out_file(SNAP_FILE);
    remove(SNAP_FILE);
    c64_log("state saved: %s (%s, %u ms)", s_snap_path, C64_CORE, (c64_micros() - t0) / 1000);
    return ok ? 0 : -1;
}

static int state_from(const char *path);

static int state_read(size_t n)
{
    const int r = emu_state_in_file(SNAP_FILE, n) ? state_from(SNAP_FILE) : -1;
    remove(SNAP_FILE);
    return r;
}

static int state_from(const char *path)
{
    char full[512];
    snprintf(full, sizeof full, "%s%s", path[0] == '/' ? "" : "/", path);
    uint8_t ours[SNAP_OURS], tail[SNAP_OURS];
    snap_ours(ours);
    FILE *f = fopen(full, "rb");
    const bool there = f != NULL && fseek(f, -(long)SNAP_OURS, SEEK_END) == 0 && fread(tail, 1, SNAP_OURS, f) == SNAP_OURS;
    if (f != NULL) {
        fclose(f);
    }
    if (!there || memcmp(tail, ours, SNAP_NAME_LEN + 6) != 0) {
        c64_log("state: %s is none of ours", full);
        return -1;
    }
    if (memcmp(tail, ours, SNAP_OURS) != 0) {
        c64_log("state: %s is %.16s's, this is %s", full, (const char *)tail + SNAP_NAME_LEN + 6, C64_CORE);
        emu_state_why(strcmp(C64_CORE, "x64") == 0 ? "saved on a Pi 4 or 5, this is a Pi 3" : "saved on a Pi 3, this isn't one");
        return -1;
    }
    autostart_reset();                  // a state over a game still starting: VICE's typing stops
    const unsigned t0 = c64_micros();
    const int r = snapshot_run(path, false);
    resources_set_int("Datasette", 1);  // VICE's reader turns every tape port device off and leaves it off (tapeport.c):
                                        // no tape would start after a state from a game without one
    memset(s_matrix, 0, sizeof s_matrix);
    keyboard_clear_keymatrix();
    c64_log("state %s: %s (%u ms)", r == 0 ? "loaded" : "not loaded", full, (c64_micros() - t0) / 1000);
    return r == 0 ? 0 : -1;
}

static void stat(char *out, size_t n)
{
    snprintf(out, n, "vice=%d frames=%u vice_us=%u vice_max_us=%u nonzero=%u rgb14=%06x warp_frames=%u", s_vice, s_frames,
             s_frame_us, s_frame_max_us, s_nonzero, (unsigned)s_rgb[14], s_warp_frames);
}

// the four ROMs VICE needs, fetched from the catalog when the card lacks one (emu_platform, once a boot)
static const char *files_wanted(void)
{
    static const char *const ROMS[] = {"kernal", "basic", "chargen", "d1541II"};
    for (unsigned i = 0; i < sizeof(ROMS) / sizeof(ROMS[0]); i++) {
        char path[32];
        snprintf(path, sizeof path, "/C64/ROMS/%s", ROMS[i]);
        FILE *f = fopen(path, "rb");
        if (f == 0) return "DOWNLOADING THE C64 ROMS";
        fclose(f);
    }
    return NULL;
}

const emu_machine_t C64_MACHINE = {
    .files_wanted = files_wanted, .files_done = "C64 ROMs downloaded",
    .id = "metaldore",                  // METALDORE; the machine's own names stay C64
    .title = "C64",
    .dir = "C64",
    .exts = EXTS,
    .ui = &emu_outer_ui,                // every machine's own screens
    .outer = &c64_outer,
    .fkeys_own = true,                  // F1 to F8 the C64's in a game: not the platform's F6 crop, F7 scaling
                                        // (their menu rows stay)
    .f11_osd = true,                    // F11 the OSD: the C64 has no F9 to F12
    .pitch = C64_PITCH,
    .overdraw = 0,
    .guard = 0,
    .palettes = 1,
    .default_palette = 0,
    .palette_label = palette_label,
    .color = color,
    .color_rgb = color_rgb,
    .load = load,
    .load_path = load_path,
    .unload = unload,
    .pal = pal,
    .mapper = mapper,
    .frame = frame,
    .samples = samples,
    .samples_stereo = samples_stereo,
    .reset = reset,
    .screen_width = screen_width,
    .screen_height = C64_H,
    .pixel_shape = pixel_shape,
    .keyboard_own = true,               // the C64's own keyboard: every key to its matrix
    .esc_own = true,                    // Esc is RUN/STOP; F12 (or a pad's Home) the menu
    .menu_caps = menu_caps,
    .state_write = state_write,
    .state_read = state_read,
    .stat = stat,
    .crop_rows = 240,                   // 720p and 1080p: the middle 240 of the 272
    .more_settings = s_rows,            // JOYSTICK SWAP
    .more_settings_n = 1,
};
