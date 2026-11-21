#include "config.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "options.h"
#include "hw.h"
#include "lib.h"
#include "log.h"
#include "main.h"
#include "os.h"
#include "ui.h"

/* -------------------------------------------------------------------------- */
/* global options */

bool opt_md5_check = true;

bool opt_fullscreen = false;
bool opt_aspect_ratio_correct = true;
bool opt_force_sw = false;
bool opt_mouse_warp_enabled = false;
int opt_screen_winw = 0;
int opt_screen_winh = 0;
int opt_screen_fsw = 0;
int opt_screen_fsh = 0;

bool opt_audio_enabled = true;
bool opt_music_enabled = true;
bool opt_sfx_enabled = true;
int opt_music_volume = 64;
int opt_sfx_volume = 100;
int opt_audiorate = 48000;
int opt_audioslice_ms = 50;
const char *opt_logfile_path = NULL;
const char *opt_soundfont_path = NULL;
bool opt_mt32_enabled = false;
const char *opt_mt32_rom1 = NULL;
const char *opt_mt32_rom2 = NULL;
#ifdef HAVE_SAMPLERATE
bool opt_use_libsamplerate = true;
int opt_libsamplerate_scale = 65;
int opt_libsamplerate_mode = 1;
#endif

/* -------------------------------------------------------------------------- */

int options_enable_bool_var(char **argv, void *var)
{
    *((bool *)var) = true;
    return 0;
}

int options_disable_bool_var(char **argv, void *var)
{
    *((bool *)var) = false;
    return 0;
}

int options_set_int_var(char **argv, void *var)
{
    *((int *)var) = atoi(argv[1]);
    return 0;
}

int options_set_str_var(char **argv, void *var)
{
    *(const char **)var = argv[1];
    return 0;
}

int options_empty_str_var(char **argv, void *var)
{
    *(const char **)var = "";
    return 0;
}

int options_notimpl(char **argv, void *var)
{
    log_error("option '%s' is not implemented (yet)", argv[0]);
    return -1;
}

int options_nop(char **argv, void *var)
{
    return 0;
}

/* -------------------------------------------------------------------------- */

static int options_set_userdir(char **argv, void *var)
{
    log_message("Setting user directory to '%s'\n", argv[1]);
    os_set_path_user(argv[1]);
    return 0;
}

static int options_set_datadir(char **argv, void *var)
{
    log_message("Setting data directory to '%s'\n", argv[1]);
    os_set_path_data(argv[1]);
    return 0;
}

static int options_set_soundfont_path(char **argv, void *var)
{
    opt_soundfont_path = argv[1];
    return 0;
}

/* -------------------------------------------------------------------------- */

static int show_usage(char **argv, void *var);

static const struct cmdline_options_s cmdline_options_early[] = {
    { "-?", 0,
      show_usage, NULL,
      NULL, "Show command line options" },
    { "-log", 1,
      options_set_str_var, (void *)&opt_logfile_path,
      "FILE.TXT", "Set log filename" },
    { "-nolog", 0,
      options_empty_str_var, (void *)&opt_logfile_path,
      NULL, "Do not create a log file" },
    { "-user", 1,
      options_set_userdir, NULL,
      "PATH", "Set user directory" },
    { NULL, 0, NULL, NULL, NULL, NULL }
};

static const struct cmdline_options_s cmdline_options_input[] = {
    { "-mousewarp", 0,
      options_enable_bool_var, (void *)&opt_mouse_warp_enabled,
      NULL, "Enable hardware mouse warp" },
    { "-nomousewarp", 0,
      options_disable_bool_var, (void *)&opt_mouse_warp_enabled,
      NULL, "Disable hardware mouse warp" },
    { NULL, 0, NULL, NULL, NULL, NULL }
};

static const struct cmdline_options_s cmdline_options_lbx[] = {
    { "-data", 1,
      options_set_datadir, NULL,
      "PATH", "Set data directory" },
    { "-md5", 0,
     options_enable_bool_var, (void *)&opt_md5_check,
     NULL, "Enable md5 check" },
    { "-nomd5", 0,
     options_disable_bool_var, (void *)&opt_md5_check,
     NULL, "Disable md5 check" },
    { NULL, 0, NULL, NULL, NULL, NULL }
};

static const struct cmdline_options_s cmdline_options_audio_early[] = {
    { "-audio", 0,
      options_enable_bool_var, (void *)&opt_audio_enabled,
      NULL, "Enable audio" },
    { "-noaudio", 0,
      options_disable_bool_var, (void *)&opt_audio_enabled,
      NULL, "Disable audio" },
    { NULL, 0, NULL, NULL, NULL, NULL }
};

static const struct cmdline_options_s cmdline_options_audio[] = {
    { "-fs", 0,
      options_enable_bool_var, (void *)&opt_fullscreen,
      NULL, "Enable fullscreen" },
    { "-window", 0,
      options_disable_bool_var, (void *)&opt_fullscreen,
      NULL, "Use windowed mode" },
    { "-aspect", 0,
      options_enable_bool_var, (void *)&opt_aspect_ratio_correct,
      NULL, "Enable aspect ratio correction" },
    { "-noaspect", 0,
      options_disable_bool_var, (void *)&opt_aspect_ratio_correct,
      NULL, "Disable aspect ratio correction" },
    { "-forcesw", 0,
      options_enable_bool_var, (void *)&opt_force_sw,
      NULL, "Force software rendering" },
    { "-noforcesw", 0,
      options_disable_bool_var, (void *)&opt_force_sw,
      NULL, "Do not force software rendering" },
    { "-winw", 1,
      options_set_int_var, (void *)&opt_screen_winw,
      "WIDTH", "Set window width" },
    { "-winh", 1,
      options_set_int_var, (void *)&opt_screen_winh,
      "HEIGHT", "Set window height" },
    { "-fsw", 1,
      options_set_int_var, (void *)&opt_screen_fsw,
      "WIDTH", "Set fullscreen width" },
    { "-fsh", 1,
      options_set_int_var, (void *)&opt_screen_fsh,
      "HEIGHT", "Set fullscreen height" },
    { "-music", 0,
      options_enable_bool_var, (void *)&opt_music_enabled,
      NULL, "Enable music" },
    { "-nomusic", 0,
      options_disable_bool_var, (void *)&opt_music_enabled,
      NULL, "Disable music" },
    { "-sfx", 0,
      options_enable_bool_var, (void *)&opt_sfx_enabled,
      NULL, "Enable SFX" },
    { "-nosfx", 0,
      options_disable_bool_var, (void *)&opt_sfx_enabled,
      NULL, "Disable SFX" },
    { "-musicvol", 1,
      options_set_int_var, (void *)&opt_music_volume,
      "VOLUME", "Set music volume (0..128)" },
    { "-sfxvol", 1,
      options_set_int_var, (void *)&opt_sfx_volume,
      "VOLUME", "Set SFX volume (0..128)" },
    { "-audiohz", 1,
      options_set_int_var, (void *)&opt_audiorate,
      "HZ", "Set audio sample rate (Hz)" },
    { "-audioms", 1,
      options_set_int_var, (void *)&opt_audioslice_ms,
      "MS", "Set max audio slice size (ms)" },
    { "-soundfont", 1,
      options_set_soundfont_path, NULL,
      "FILE.SF2", "Set soundfont path" },
    { "-mt32", 0,
      options_enable_bool_var, (void *)&opt_mt32_enabled,
      NULL, "Enable MT-32 XMIDI rendering (needs libmt32emu and ROMs)" },
    { "-nomt32", 0,
      options_disable_bool_var, (void *)&opt_mt32_enabled,
      NULL, "Disable MT-32 XMIDI rendering" },
    { "-mt32rom1", 1,
      options_set_str_var, (void *)&opt_mt32_rom1,
      "FILE.ROM", "Set MT-32 control ROM path" },
    { "-mt32rom2", 1,
      options_set_str_var, (void *)&opt_mt32_rom2,
      "FILE.ROM", "Set MT-32 PCM ROM path" },
#ifdef HAVE_SAMPLERATE
    { "-libsr", 0,
      options_enable_bool_var, (void *)&opt_use_libsamplerate,
      NULL, "Use libsamplerate" },
    { "-nolibsr", 0,
      options_disable_bool_var, (void *)&opt_use_libsamplerate,
      NULL, "Do not use libsamplerate" },
    { "-libsrscale", 1,
      options_set_int_var, (void *)&opt_libsamplerate_scale,
      "PERCENT", "libsamplerate scaling %" },
    { "-libsrmode", 1,
      options_set_int_var, (void *)&opt_libsamplerate_mode,
      "MODE", "libsamplerate mode (0 = best, 4 = worst)" },
#endif
    { NULL, 0, NULL, NULL, NULL, NULL }
};

/* -------------------------------------------------------------------------- */

static int get_options_w(const struct cmdline_options_s *opts, int lmax)
{
    int i = 0;
    while (opts[i].str != NULL) {
        int l;
        l = strlen(opts[i].str) + 1;
        if (opts[i].str_param) {
            l += strlen(opts[i].str_param);
        }
        if (l > lmax) {
            lmax = l;
        }
        ++i;
    }
    return lmax;
}

static void show_options(const struct cmdline_options_s *opts, int lmax)
{
    int i = 0;
    char fmt1[16];
    char fmt2[16];
    sprintf(fmt1, "    %%-%is ", lmax);
    sprintf(fmt2, "%%s\n%%-%is", lmax + 5);
    while (opts[i].str != NULL) {
        char buf[128];
        if (opts[i].str_help) {
            const char *p, *q;
            sprintf(buf, "%s %s", opts[i].str, opts[i].str_param ? opts[i].str_param : "");
            log_message(fmt1, buf);
            p = opts[i].str_help;
            while ((q = strchr(p, '\n')) != NULL) {
                int len;
                len = q - p;
                memcpy(buf, p, len);
                buf[len] = '\0';
                log_message(fmt2, buf, "");
                p = q + 1;
            }
            log_message("%s\n", p);
        }
        ++i;
    }
}

static int show_usage(char **argv, void *var)
{
    options_show_usage();
    return -1;
}

/* -------------------------------------------------------------------------- */

static const struct cmdline_options_s *find_option_do(const char *name, const struct cmdline_options_s *cmds)
{
    while (cmds->str != NULL) {
        if (strcmp(name, cmds->str) == 0) {
            return cmds;
        }
        ++cmds;
    }

    return NULL;
}

static const struct cmdline_options_s *find_option(const char *name, bool early, bool *was_early)
{
    const struct cmdline_options_s *o = NULL;

    if (0
      || (o = find_option_do(name, cmdline_options_early))
      || (ui_use_audio && (o = find_option_do(name, cmdline_options_audio_early)))
      || (o = find_option_do(name, main_cmdline_options_early))
    ) {
        *was_early = true;
        return o;
    }
    if (0
      || (hw_use_mouse && (o = find_option_do(name, cmdline_options_input)))
      || (main_use_lbx && (o = find_option_do(name, cmdline_options_lbx)))
      || (ui_use_audio && (o = find_option_do(name, cmdline_options_audio)))
      || (o = find_option_do(name, hw_cmdline_options))
      || (o = find_option_do(name, ui_cmdline_options))
      || (o = find_option_do(name, main_cmdline_options))
    ) {
        *was_early = false;
        return o;
    }

    return NULL;
}

/* -------------------------------------------------------------------------- */

static int options_parse_do(int argc, char **argv, bool early)
{
    int i = 1;
    int num;
    bool was_early;
    const struct cmdline_options_s *o;

    while (i < argc) {
        switch (argv[i][0]) {
            case '+':
            case '-':
                o = find_option(argv[i], early, &was_early);

                if (!o) {
                    log_error("unknown option '%s'\n", argv[i]);
                    show_usage(NULL, NULL);
                    return -1;
                }

                num = o->num_param;

                if (num >= (argc - i)) {
                    log_error("option '%s' is missing the parameter\n", argv[i]);
                    return -1;
                }

                if (early == was_early) {
                    if (o->handle(&argv[i], o->var) < 0) {
                        return -1;
                    }
                }

                i += num;
                break;

            default:
                if (!early) {
                    if (main_handle_option(argv[i]) < 0) {
                        log_warning("ignoring unhandled parameter '%s'\n", argv[i]);
                    }
                }
                break;
        }

        ++i;
    }
    return 0;
}

/* -------------------------------------------------------------------------- */

int options_parse_early(int argc, char **argv)
{
    return options_parse_do(argc, argv, true);
}

int options_parse(int argc, char **argv)
{
    return options_parse_do(argc, argv, false);
}

void options_show_usage(void)
{
    int lmax = 0;
    log_message_direct(PACKAGE_NAME " v" PACKAGE_VERSION "\n");
    if (main_usage) {
        main_usage();
    }
    log_message_direct("Options:\n");

    lmax = get_options_w(cmdline_options_early, lmax);
    if (hw_use_mouse) {
        lmax = get_options_w(cmdline_options_input, lmax);
    }
    if (main_use_lbx) {
        lmax = get_options_w(cmdline_options_lbx, lmax);
    }
    if (ui_use_audio) {
        lmax = get_options_w(cmdline_options_audio_early, lmax);
        lmax = get_options_w(cmdline_options_audio, lmax);
    }
    lmax = get_options_w(hw_cmdline_options, lmax);
    lmax = get_options_w(ui_cmdline_options, lmax);
    lmax = get_options_w(main_cmdline_options_early, lmax);
    lmax = get_options_w(main_cmdline_options, lmax);

    show_options(cmdline_options_early, lmax);
    if (hw_use_mouse) {
        show_options(cmdline_options_input, lmax);
    }
    if (main_use_lbx) {
        show_options(cmdline_options_lbx, lmax);
    }
    if (ui_use_audio) {
        show_options(cmdline_options_audio_early, lmax);
        show_options(cmdline_options_audio, lmax);
    }
    show_options(hw_cmdline_options, lmax);
    show_options(ui_cmdline_options, lmax);
    show_options(main_cmdline_options_early, lmax);
    show_options(main_cmdline_options, lmax);
}
