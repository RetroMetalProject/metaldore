// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
/*
 * VICE's platform half for RaspMetal's C64 (the probe): what VICE's
 * core calls and each port supplies, written for components/emu_platform after the shape of BMC64's
 * arch/raspi (its archdep.c, missing.c, videoarch.c), which this replaces. VICE's own arch/shared helpers are
 * not built: without an operating system they stop the emulator (archdep_path_is_relative), as BMC64 found.
 *
 * - Files: the card's root is FatFs's '/'. The ROMs (the user's: kernal, basic, chargen, d1541II) in /C64/ROMS,
 *   VICE's settings file /C64/vice.ini (not written by the probe).
 * - Video: VICE draws its 8-bit draw buffer itself (no draw-buffer callback); machine/c64.c copies the visible
 *   part into the platform's frame once a frame, from vsyncarch_postsync, and hands the core back there.
 * - Time: one frame of VICE's time a frame (vsyncarch_gettime), so it never skips or sleeps; the platform
 *   paces the frames.
 * - Sound: BMC64's "raspi" sound device (sounddrv/soundraspi.c) calls circle_sound_*, here: the frame's samples
 *   to machine/c64.c, the buffer reported a fragment full so VICE's exact sync (-soundsync 2) neither pads nor
 *   drops.
 * - BMC64's other hooks in VICE's core (RASPI_COMPILE): circle_cycles_per_sec, raspi_video_load_palette,
 *   raspi_keymap_changed, raspi_userport_enabled and sem_inc/sem_dec (the second SID's job, run inline).
 */
#include "vice.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "archdep.h"
#include "console.h"
#include "joy.h"
#include "kbdbuf.h"
#include "kbd.h"
#include "keyboard.h"
#include "lib.h"
#include "log.h"
#include "machine.h"
#include "monitor.h"
#include "mousedrv.h"
#include "palette.h"
#include "ui.h"
#include "uiapi.h"
#include "uimon.h"
#include "util.h"
#include "video.h"
#include "videoarch.h"

#include "c64glue.h"

/* ---------------------------------------------------------------- files (archdep) */

#define C64_DIR  "/C64"
#define ROM_DIR  "/C64/ROMS"

static char *s_program_name;

int archdep_init(int *argc, char **argv)
{
    (void)argc;
    (void)argv;
    return 0;
}

const char *archdep_program_name(void)
{
    if (s_program_name == NULL) {
        s_program_name = lib_stralloc("x64sc");
    }
    return s_program_name;
}

const char *archdep_boot_path(void)
{
    return C64_DIR;
}

const char *archdep_home_path(void)
{
    return C64_DIR;
}

char *archdep_user_config_path(void)
{
    static char *path;
    if (path == NULL) {
        path = lib_stralloc(C64_DIR);
    }
    return path;
}

char *archdep_default_sysfile_pathlist(const char *emu_id)
{
    (void)emu_id;
    return lib_stralloc(ROM_DIR);       // sysfile.c frees it
}

char *archdep_default_resource_file_name(void)
{
    return util_concat(C64_DIR, "/vice.ini", NULL);
}

char *archdep_make_backup_filename(const char *fname)
{
    char *tmp = util_concat(fname, NULL);
    tmp[strlen(tmp) - 1] = '~';
    return tmp;
}

char *archdep_default_fliplist_file_name(void)
{
    static char *fname;
    lib_free(fname);
    fname = util_concat(C64_DIR, "/fliplist-", machine_get_name(), ".vfl", NULL);
    return fname;
}

char *archdep_default_rtc_file_name(void)
{
    static char *fname;
    lib_free(fname);
    fname = util_concat(C64_DIR, "/vice.rtc", NULL);
    return fname;
}

char *archdep_default_autostart_disk_image_file_name(void)
{
    return util_concat(C64_DIR, "/autostart-", machine_get_name(), ".d64", NULL);
}

FILE *archdep_open_default_log_file(void)
{
    return NULL;
}

int archdep_default_logger(const char *level_string, const char *txt)
{
    c64_log("%s%s", level_string, txt);
    return 0;
}

int archdep_path_is_relative(const char *path)
{
    return path == NULL || *path != '/';
}

int archdep_spawn(const char *name, char **argv, char **pstdout_redir, const char *stderr_redir)
{
    (void)argv;
    (void)pstdout_redir;
    (void)stderr_redir;
    log_error(LOG_DEFAULT, "no programs to run: %s", name);
    return -1;
}

int archdep_expand_path(char **return_path, const char *orig_name)
{
    *return_path = lib_stralloc(orig_name);
    return 0;
}

void archdep_sanitize_filename(char *name)
{
    static const char illegal[] = "/\\?*:|\"<>";
    for (; *name != '\0'; name++) {
        if (strchr(illegal, *name) != NULL) {
            *name = '_';
        }
    }
}

void archdep_startup_log_error(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    char *tmp = lib_mvsprintf(format, args);
    va_end(args);
    c64_log("startup: %s", tmp);
    lib_free(tmp);
}

char *archdep_quote_parameter(const char *name)
{
    return lib_stralloc(name);
}

char *archdep_filename_parameter(const char *name)
{
    return lib_stralloc(name);
}

char *archdep_tmpnam(void)
{
    static unsigned n;
    char name[32];
    snprintf(name, sizeof name, C64_DIR "/vice%u.tmp", n++);
    return lib_stralloc(name);
}

FILE *archdep_mkstemp_fd(char **filename, const char *mode)
{
    char *tmp = archdep_tmpnam();
    FILE *fd = fopen(tmp, mode);
    if (fd == NULL) {
        lib_free(tmp);
        return NULL;
    }
    *filename = tmp;
    return fd;
}

int archdep_mkdir(const char *pathname, int mode)
{
    (void)mode;
    return mkdir(pathname, 0777);
}

int archdep_rmdir(const char *pathname)
{
    return rmdir(pathname);
}

int archdep_stat(const char *file_name, unsigned int *len, unsigned int *isdir)
{
    struct stat st;
    if (file_name == NULL || stat(file_name, &st) != 0) {
        *len = 0;
        *isdir = 0;
        return -1;
    }
    *len = (unsigned int)st.st_size;
    *isdir = S_ISDIR(st.st_mode) ? 1 : 0;
    return 0;
}

int archdep_fix_permissions(const char *file_name)
{
    (void)file_name;
    return 0;
}

int archdep_file_is_blockdev(const char *name)
{
    (void)name;
    return 0;
}

int archdep_file_is_chardev(const char *name)
{
    (void)name;
    return 0;
}

int archdep_rename(const char *oldpath, const char *newpath)
{
    return rename(oldpath, newpath);
}

void archdep_shutdown(void)
{
}

char *archdep_extra_title_text(void)
{
    return NULL;
}

void archdep_vice_exit(int excode)
{
    c64_log("VICE asked to exit (%d)", excode);
}

int archdep_vice_atexit(void (*function)(void))
{
    (void)function;
    return 0;
}

int archdep_rtc_get_centisecond(void)
{
    return 0;
}

void archdep_signals_init(int do_core_dumps)
{
    (void)do_core_dumps;
}

void signals_init(int do_core_dumps)
{
    (void)do_core_dumps;
}

void main_exit(void)
{
}

// newlib has neither: VICE's ioutil.c (ioutil_getcwd's fallback) and its file checks
#include <errno.h>
char *getwd(char *buf)
{
    strcpy(buf, "/");
    return buf;
}

int access(const char *path, int mode)
{
    (void)mode;
    struct stat st;
    if (stat(path, &st) != 0) {
        errno = ENOENT;
        return -1;
    }
    return 0;
}

/* ---------------------------------------------------------------- video */

#define TICKS_PER_FRAME 10000UL         // VICE's clock: this many a frame, whatever the rate

static struct video_canvas_s *s_vic_canvas;
static unsigned long s_ticks;

int video_init(void)
{
    return 0;
}

void video_shutdown(void)
{
}

int video_arch_resources_init(void)
{
    return 0;
}

void video_arch_resources_shutdown(void)
{
}

int video_arch_cmdline_options_init(void)
{
    return 0;
}

void video_arch_canvas_init(struct video_canvas_s *canvas)
{
    canvas->video_draw_buffer_callback = NULL;  // VICE allocates its own draw buffer
    canvas->raster_skip = 1;
    canvas->raster_lines = 0;
    canvas->refreshrate = (float)c64_cycles_per_sec() / (float)c64_cycles_per_frame();
    if (s_vic_canvas == NULL) {
        s_vic_canvas = canvas;
    }
}

struct video_canvas_s *video_canvas_create(struct video_canvas_s *canvas, unsigned int *width,
                                           unsigned int *height, int mapped)
{
    (void)mapped;
    canvas->draw_buffer->canvas_physical_width = *width;
    canvas->draw_buffer->canvas_physical_height = *height;
    canvas->videoconfig->external_palette = 1;      // raspi_video_load_palette below
    canvas->videoconfig->external_palette_name = "RASPI";
    c64_log("canvas %ux%u", *width, *height);
    return canvas;
}

void video_canvas_destroy(struct video_canvas_s *canvas)
{
    (void)canvas;
}

void video_canvas_refresh(struct video_canvas_s *canvas, unsigned int xs, unsigned int ys,
                          unsigned int xi, unsigned int yi, unsigned int w, unsigned int h)
{
    // Whole frames are taken at vsyncarch_postsync
    (void)canvas;
    (void)xs;
    (void)ys;
    (void)xi;
    (void)yi;
    (void)w;
    (void)h;
}

void video_canvas_resize(struct video_canvas_s *canvas, char resize_canvas)
{
    (void)canvas;
    (void)resize_canvas;
}

char video_canvas_can_resize(struct video_canvas_s *canvas)
{
    (void)canvas;
    return 0;
}

int video_canvas_set_palette(struct video_canvas_s *canvas, palette_t *p)
{
    canvas->palette = p;                // machine/c64.c takes it at the frame's end
    return 0;
}

// VICE's colours: pepto's PAL palette (VICE 3.3's default, data/C64/pepto-pal.vpl)
static const uint8_t s_pepto_pal[16][3] = {
    {0x00, 0x00, 0x00}, {0xFF, 0xFF, 0xFF}, {0x68, 0x37, 0x2B}, {0x70, 0xA4, 0xB2},
    {0x6F, 0x3D, 0x86}, {0x58, 0x8D, 0x43}, {0x35, 0x28, 0x79}, {0xB8, 0xC7, 0x6F},
    {0x6F, 0x4F, 0x25}, {0x43, 0x39, 0x00}, {0x9A, 0x67, 0x59}, {0x44, 0x44, 0x44},
    {0x6C, 0x6C, 0x6C}, {0x9A, 0xD2, 0x84}, {0x6C, 0x5E, 0xB5}, {0x95, 0x95, 0x95}};

palette_t *raspi_video_load_palette(int num_entries, char *name)
{
    (void)name;
    palette_t *palette = palette_create((unsigned)num_entries, NULL);
    for (int i = 0; i < num_entries; i++) {
        const uint8_t *c = s_pepto_pal[i & 15];
        palette->entries[i].red = c[0];
        palette->entries[i].green = c[1];
        palette->entries[i].blue = c[2];
        palette->entries[i].dither = 0;
    }
    return palette;
}

void fullscreen_capability(struct cap_fullscreen_s *cap_fullscreen)
{
    (void)cap_fullscreen;
}

/* ---------------------------------------------------------------- time */

unsigned long vsyncarch_frequency(void)
{
    return (unsigned long)((double)TICKS_PER_FRAME * c64_cycles_per_sec() / c64_cycles_per_frame());
}

unsigned long vsyncarch_gettime(void)
{
    return s_ticks;
}

void vsyncarch_init(void)
{
}

void vsyncarch_presync(void)
{
    kbdbuf_flush();                     // typed text (autostart's LOAD) into the C64's buffer, as BMC64
}

void vsyncarch_postsync(void)
{
    s_ticks += TICKS_PER_FRAME;
    c64_frame_done(s_vic_canvas);       // the picture to the platform, and the core back to it
}

void vsyncarch_sleep(unsigned long delay)
{
    (void)delay;                        // the platform paces the frames
}

void vsyncarch_display_speed(double speed, double fps, int warp_enabled)
{
    (void)speed;
    (void)fps;
    (void)warp_enabled;
}

/* ---------------------------------------------------------------- sound (BMC64's "raspi" device) */

#define FRAG_SIZE 128                   // samples
#define FRAG_NR   32

int circle_sound_init(const char *param, int *speed, int *fragsize, int *fragnr, int *channels)
{
    (void)param;
    *speed = C64_SOUND_HZ;
    *fragsize = FRAG_SIZE;
    *fragnr = FRAG_NR;
    *channels = 1;
    c64_log("sound %d Hz, %d channel(s)", *speed, *channels);
    return 0;
}

int circle_sound_write(int16_t *pbuf, size_t nr)
{
    c64_sound(pbuf, nr);
    return 0;
}

void circle_sound_close(void)
{
}

int circle_sound_suspend(void)
{
    return 0;
}

int circle_sound_resume(void)
{
    return 0;
}

unsigned int circle_sound_bufferspace(void)
{
    // A fragment queued, the rest free: VICE sees neither an underrun nor a full buffer
    return FRAG_SIZE * (FRAG_NR - 1);
}

/* ---------------------------------------------------------------- BMC64's hooks in VICE's core */

int circle_cycles_per_sec(void)
{
    return c64_cycles_per_sec();
}

int raspi_userport_enabled = 0;

void raspi_keymap_changed(int row, int col, signed long sym)
{
    (void)row;
    (void)col;
    (void)sym;
}

// The second SID's samples (sid/sid.c, RASPI_COMPILE): BMC64 computes them on another core; here at once
extern int (*sid_job_func)(struct sound_s *psid, short *pbuf, int nr, int interleave, int *delta_t);
extern struct sound_s *sid_job_psid;
extern int16_t *sid_job_pbuf;
extern int sid_job_nr;
extern int sid_job_delta_t;
extern uint32_t sid_job;

void sem_inc(uint32_t *sem)
{
    if (sem == &sid_job && sid_job_func != NULL) {
        sid_job_func(sid_job_psid, sid_job_pbuf, sid_job_nr, 2, &sid_job_delta_t);
    }
}

void sem_dec(uint32_t *sem)
{
    (void)sem;
}

/* ---------------------------------------------------------------- keyboard, joystick, mouse */

void kbd_arch_init(void)
{
}

int kbd_arch_get_host_mapping(void)
{
    return KBD_MAPPING_US;
}

signed long kbd_arch_keyname_to_keynum(char *keyname)
{
    return atoi(keyname);
}

const char *kbd_arch_keynum_to_keyname(signed long keynum)
{
    static char name[16];
    snprintf(name, sizeof name, "%ld", keynum);
    return name;
}

void kbd_initialize_numpad_joykeys(int *joykeys)
{
    (void)joykeys;
}

int joy_arch_init(void)
{
    return 0;
}

int joy_arch_resources_init(void)
{
    return 0;
}

int joy_arch_cmdline_options_init(void)
{
    return 0;
}

int joy_arch_set_device(int port_idx, int new_dev)
{
    (void)port_idx;
    (void)new_dev;
    return 0;
}

int mousedrv_resources_init(mouse_func_t *funcs)
{
    (void)funcs;
    return 0;
}

int mousedrv_cmdline_options_init(void)
{
    return 0;
}

void mousedrv_init(void)
{
}

void mousedrv_mouse_changed(void)
{
}

int mousedrv_get_x(void)
{
    return 0;
}

int mousedrv_get_y(void)
{
    return 0;
}

unsigned long mousedrv_get_timestamp(void)
{
    return s_ticks;
}

/* ---------------------------------------------------------------- the UI: the platform's screens */

int ui_init(int *argc, char **argv)
{
    (void)argc;
    (void)argv;
    return 0;
}

int ui_init_finish(void)
{
    return 0;
}

int ui_init_finalize(void)
{
    return 0;
}

int ui_resources_init(void)
{
    return 0;
}

void ui_resources_shutdown(void)
{
}

int ui_cmdline_options_init(void)
{
    return 0;
}

void ui_shutdown(void)
{
}

int c64scui_init_early(void)
{
    return 0;
}

int c64scui_init(void)
{
    return 0;
}

void c64scui_shutdown(void)
{
}

int c64ui_init_early(void)              // the fast C64's (x64, the Pi 3 family)
{
    return 0;
}

int c64ui_init(void)
{
    return 0;
}

void c64ui_shutdown(void)
{
}

void ui_error(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    char *tmp = lib_mvsprintf(format, args);
    va_end(args);
    c64_log("VICE: %s", tmp);
    lib_free(tmp);
}

ui_jam_action_t ui_jam_dialog(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    char *tmp = lib_mvsprintf(format, args);
    va_end(args);
    c64_log("VICE: %s", tmp);
    lib_free(tmp);
    return UI_JAM_NONE;
}

int ui_extend_image_dialog(void)
{
    return 0;
}

char *ui_get_file(const char *format, ...)
{
    (void)format;
    return NULL;
}

void ui_update_menus(void)
{
}

void ui_pause_emulation(int flag)
{
    (void)flag;
}

int ui_emulation_is_paused(void)
{
    return 0;
}

void ui_display_drive_led(int drive_number, unsigned int pwm1, unsigned int led_pwm2)
{
    (void)drive_number;
    (void)pwm1;
    (void)led_pwm2;
}

void ui_display_drive_track(unsigned int drive_number, unsigned int drive_base, unsigned int half_track_number)
{
    (void)drive_number;
    (void)drive_base;
    (void)half_track_number;
}

void ui_display_drive_current_image(unsigned int drive_number, const char *image)
{
    (void)drive_number;
    (void)image;
}

void ui_enable_drive_status(ui_drive_enable_t state, int *drive_led_color)
{
    (void)state;
    (void)drive_led_color;
}

void ui_display_tape_counter(int counter)
{
    (void)counter;
}

void ui_display_tape_motor_status(int motor)
{
    (void)motor;
}

void ui_display_tape_control_status(int control)
{
    (void)control;
}

void ui_display_tape_current_image(const char *image)
{
    (void)image;
}

void ui_set_tape_status(int tape_status)
{
    (void)tape_status;
}

void ui_display_recording(int recording_status)
{
    (void)recording_status;
}

void ui_display_playback(int playback_status, char *version)
{
    (void)playback_status;
    (void)version;
}

void ui_display_event_time(unsigned int current, unsigned int total)
{
    (void)current;
    (void)total;
}

void ui_display_joyport(uint8_t *joyport)
{
    (void)joyport;
}

void ui_display_volume(int vol)
{
    (void)vol;
}

int console_init(void)
{
    return 0;
}

int console_close_all(void)
{
    return 0;
}

/* ---------------------------------------------------------------- the monitor: none */

struct console_s *uimon_window_open(void)
{
    return NULL;
}

struct console_s *uimon_window_resume(void)
{
    return NULL;
}

void uimon_window_suspend(void)
{
}

void uimon_window_close(void)
{
}

int uimon_out(const char *buffer)
{
    (void)buffer;
    return 0;
}

char *uimon_get_in(char **ppchCommandLine, const char *prompt)
{
    (void)ppchCommandLine;
    (void)prompt;
    return NULL;
}

void uimon_notify_change(void)
{
}

void uimon_set_interface(struct monitor_interface_s **monitor_interface_init, int count)
{
    (void)monitor_interface_init;
    (void)count;
}
