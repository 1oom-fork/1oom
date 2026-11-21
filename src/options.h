#ifndef INC_1OOM_OPTIONS_H
#define INC_1OOM_OPTIONS_H

#include "types.h"

extern bool opt_md5_check;

extern bool opt_fullscreen;
extern bool opt_aspect_ratio_correct;
extern bool opt_force_sw;
extern bool opt_mouse_warp_enabled;
extern int opt_screen_winw;
extern int opt_screen_winh;
extern int opt_screen_fsw;
extern int opt_screen_fsh;

extern bool opt_audio_enabled;
extern bool opt_music_enabled;
extern bool opt_sfx_enabled;
extern int opt_music_volume;
extern int opt_sfx_volume;
extern int opt_audiorate;
extern int opt_audioslice_ms;
extern const char *opt_logfile_path;
extern const char *opt_soundfont_path;
extern bool opt_mt32_enabled;
extern const char *opt_mt32_rom1;
extern const char *opt_mt32_rom2;
#ifdef HAVE_SAMPLERATE
extern bool opt_use_libsamplerate;
extern int opt_libsamplerate_scale;
extern int opt_libsamplerate_mode;
#endif

struct cmdline_options_s {
    const char *str;
    int num_param;
    int (*handle)(char **argv, void *var);
    void *var;
    const char *str_param;
    const char *str_help;
};

extern int options_enable_bool_var(char **argv, void *var);
extern int options_disable_bool_var(char **argv, void *var);
extern int options_set_int_var(char **argv, void *var);
extern int options_set_str_var(char **argv, void *var);
extern int options_empty_str_var(char **argv, void *var);

extern int options_parse_early(int argc, char **argv);
extern int options_parse(int argc, char **argv);
extern void options_show_usage(void);

#endif
