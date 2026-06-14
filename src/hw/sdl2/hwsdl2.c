#include "config.h"

#include <stdio.h>
#include <stdlib.h>

#ifdef HAVE_SDL2MAIN
#include "SDL2/SDL_main.h"
#endif

#include "SDL2/SDL.h"

#include "hw_internal.h"

#include "hwsdl2_opt.h"
#include "hwsdl2_video.h"
#include "main.h"
#include "options.h"

/* -------------------------------------------------------------------------- */

const char *idstr_hw = "sdl2";

/* -------------------------------------------------------------------------- */

static mookey_t key_xlat_scan[SDL_NUM_SCANCODES];

static void build_key_xlat(void)
{
    memset(key_xlat_scan, 0, sizeof(key_xlat_scan));
    key_xlat_scan[SDL_SCANCODE_BACKSPACE] = MOO_KEY_BACKSPACE;
    key_xlat_scan[SDL_SCANCODE_TAB] = MOO_KEY_TAB;
    key_xlat_scan[SDL_SCANCODE_RETURN] = MOO_KEY_RETURN;
    key_xlat_scan[SDL_SCANCODE_ESCAPE] = MOO_KEY_ESCAPE;
    key_xlat_scan[SDL_SCANCODE_SPACE] = MOO_KEY_SPACE;
    key_xlat_scan[SDL_SCANCODE_MINUS] = MOO_KEY_MINUS;
    key_xlat_scan[SDL_SCANCODE_EQUALS] = MOO_KEY_EQUALS;
    key_xlat_scan[SDL_SCANCODE_LEFTBRACKET] = MOO_KEY_LEFTBRACKET;
    key_xlat_scan[SDL_SCANCODE_RIGHTBRACKET] = MOO_KEY_RIGHTBRACKET;
    key_xlat_scan[SDL_SCANCODE_BACKSLASH] = MOO_KEY_BACKSLASH;
    key_xlat_scan[SDL_SCANCODE_SEMICOLON] = MOO_KEY_SEMICOLON;
    key_xlat_scan[SDL_SCANCODE_APOSTROPHE] = MOO_KEY_QUOTE;
    key_xlat_scan[SDL_SCANCODE_GRAVE] = MOO_KEY_BACKQUOTE;
    key_xlat_scan[SDL_SCANCODE_COMMA] = MOO_KEY_COMMA;
    key_xlat_scan[SDL_SCANCODE_PERIOD] = MOO_KEY_PERIOD;
    key_xlat_scan[SDL_SCANCODE_SLASH] = MOO_KEY_SLASH;
    key_xlat_scan[SDL_SCANCODE_0] = MOO_KEY_0;
    key_xlat_scan[SDL_SCANCODE_1] = MOO_KEY_1;
    key_xlat_scan[SDL_SCANCODE_2] = MOO_KEY_2;
    key_xlat_scan[SDL_SCANCODE_3] = MOO_KEY_3;
    key_xlat_scan[SDL_SCANCODE_4] = MOO_KEY_4;
    key_xlat_scan[SDL_SCANCODE_5] = MOO_KEY_5;
    key_xlat_scan[SDL_SCANCODE_6] = MOO_KEY_6;
    key_xlat_scan[SDL_SCANCODE_7] = MOO_KEY_7;
    key_xlat_scan[SDL_SCANCODE_8] = MOO_KEY_8;
    key_xlat_scan[SDL_SCANCODE_9] = MOO_KEY_9;
    key_xlat_scan[SDL_SCANCODE_A] = MOO_KEY_a;
    key_xlat_scan[SDL_SCANCODE_B] = MOO_KEY_b;
    key_xlat_scan[SDL_SCANCODE_C] = MOO_KEY_c;
    key_xlat_scan[SDL_SCANCODE_D] = MOO_KEY_d;
    key_xlat_scan[SDL_SCANCODE_E] = MOO_KEY_e;
    key_xlat_scan[SDL_SCANCODE_F] = MOO_KEY_f;
    key_xlat_scan[SDL_SCANCODE_G] = MOO_KEY_g;
    key_xlat_scan[SDL_SCANCODE_H] = MOO_KEY_h;
    key_xlat_scan[SDL_SCANCODE_I] = MOO_KEY_i;
    key_xlat_scan[SDL_SCANCODE_J] = MOO_KEY_j;
    key_xlat_scan[SDL_SCANCODE_K] = MOO_KEY_k;
    key_xlat_scan[SDL_SCANCODE_L] = MOO_KEY_l;
    key_xlat_scan[SDL_SCANCODE_M] = MOO_KEY_m;
    key_xlat_scan[SDL_SCANCODE_N] = MOO_KEY_n;
    key_xlat_scan[SDL_SCANCODE_O] = MOO_KEY_o;
    key_xlat_scan[SDL_SCANCODE_P] = MOO_KEY_p;
    key_xlat_scan[SDL_SCANCODE_Q] = MOO_KEY_q;
    key_xlat_scan[SDL_SCANCODE_R] = MOO_KEY_r;
    key_xlat_scan[SDL_SCANCODE_S] = MOO_KEY_s;
    key_xlat_scan[SDL_SCANCODE_T] = MOO_KEY_t;
    key_xlat_scan[SDL_SCANCODE_U] = MOO_KEY_u;
    key_xlat_scan[SDL_SCANCODE_V] = MOO_KEY_v;
    key_xlat_scan[SDL_SCANCODE_W] = MOO_KEY_w;
    key_xlat_scan[SDL_SCANCODE_X] = MOO_KEY_x;
    key_xlat_scan[SDL_SCANCODE_Y] = MOO_KEY_y;
    key_xlat_scan[SDL_SCANCODE_Z] = MOO_KEY_z;
    key_xlat_scan[SDL_SCANCODE_DELETE] = MOO_KEY_DELETE;
    key_xlat_scan[SDL_SCANCODE_F1] = MOO_KEY_F1;
    key_xlat_scan[SDL_SCANCODE_F2] = MOO_KEY_F2;
    key_xlat_scan[SDL_SCANCODE_F3] = MOO_KEY_F3;
    key_xlat_scan[SDL_SCANCODE_F4] = MOO_KEY_F4;
    key_xlat_scan[SDL_SCANCODE_F5] = MOO_KEY_F5;
    key_xlat_scan[SDL_SCANCODE_F6] = MOO_KEY_F6;
    key_xlat_scan[SDL_SCANCODE_F7] = MOO_KEY_F7;
    key_xlat_scan[SDL_SCANCODE_F8] = MOO_KEY_F8;
    key_xlat_scan[SDL_SCANCODE_F9] = MOO_KEY_F9;
    key_xlat_scan[SDL_SCANCODE_F10] = MOO_KEY_F10;
    key_xlat_scan[SDL_SCANCODE_F11] = MOO_KEY_F11;
    key_xlat_scan[SDL_SCANCODE_F12] = MOO_KEY_F12;
    key_xlat_scan[SDL_SCANCODE_PAUSE] = MOO_KEY_PAUSE;
    key_xlat_scan[SDL_SCANCODE_INSERT] = MOO_KEY_INSERT;
    key_xlat_scan[SDL_SCANCODE_HOME] = MOO_KEY_HOME;
    key_xlat_scan[SDL_SCANCODE_PAGEUP] = MOO_KEY_PAGEUP;
    key_xlat_scan[SDL_SCANCODE_END] = MOO_KEY_END;
    key_xlat_scan[SDL_SCANCODE_PAGEDOWN] = MOO_KEY_PAGEDOWN;
    key_xlat_scan[SDL_SCANCODE_RIGHT] = MOO_KEY_RIGHT;
    key_xlat_scan[SDL_SCANCODE_LEFT] = MOO_KEY_LEFT;
    key_xlat_scan[SDL_SCANCODE_DOWN] = MOO_KEY_DOWN;
    key_xlat_scan[SDL_SCANCODE_UP] = MOO_KEY_UP;
    key_xlat_scan[SDL_SCANCODE_CLEAR] = MOO_KEY_CLEAR;
    key_xlat_scan[SDL_SCANCODE_KP_0] = MOO_KEY_KP0;
    key_xlat_scan[SDL_SCANCODE_KP_1] = MOO_KEY_KP1;
    key_xlat_scan[SDL_SCANCODE_KP_2] = MOO_KEY_KP2;
    key_xlat_scan[SDL_SCANCODE_KP_3] = MOO_KEY_KP3;
    key_xlat_scan[SDL_SCANCODE_KP_4] = MOO_KEY_KP4;
    key_xlat_scan[SDL_SCANCODE_KP_5] = MOO_KEY_KP5;
    key_xlat_scan[SDL_SCANCODE_KP_6] = MOO_KEY_KP6;
    key_xlat_scan[SDL_SCANCODE_KP_7] = MOO_KEY_KP7;
    key_xlat_scan[SDL_SCANCODE_KP_8] = MOO_KEY_KP8;
    key_xlat_scan[SDL_SCANCODE_KP_9] = MOO_KEY_KP9;
    key_xlat_scan[SDL_SCANCODE_KP_PERIOD] = MOO_KEY_KP_PERIOD;
    key_xlat_scan[SDL_SCANCODE_KP_DIVIDE] = MOO_KEY_KP_DIVIDE;
    key_xlat_scan[SDL_SCANCODE_KP_MULTIPLY] = MOO_KEY_KP_MULTIPLY;
    key_xlat_scan[SDL_SCANCODE_KP_MINUS] = MOO_KEY_KP_MINUS;
    key_xlat_scan[SDL_SCANCODE_KP_PLUS] = MOO_KEY_KP_PLUS;
    key_xlat_scan[SDL_SCANCODE_KP_ENTER] = MOO_KEY_KP_ENTER;
    key_xlat_scan[SDL_SCANCODE_KP_EQUALS] = MOO_KEY_KP_EQUALS;
    key_xlat_scan[SDL_SCANCODE_AC_BACK] = MOO_KEY_AC_BACK;
}

/* -------------------------------------------------------------------------- */

static void hw_mouse_button(int i, int pressed)
{
    if (hw_mouse_enabled) {
        int b = mouse_buttons;
        if (i == (int)SDL_BUTTON_LEFT) {
            if (pressed) {
                b |= MOUSE_BUTTON_MASK_LEFT;
            } else {
                b &= ~MOUSE_BUTTON_MASK_LEFT;
            }
        } else if (i == (int)SDL_BUTTON_RIGHT) {
            if (pressed) {
                b |= MOUSE_BUTTON_MASK_RIGHT;
            } else {
                b &= ~MOUSE_BUTTON_MASK_RIGHT;
            }
        }
        mouse_set_buttons_from_hw(b);
    }

    if (pressed) {
        if (hw_mouse_enabled) {
            if (i == (int)SDL_BUTTON_MIDDLE) {
                hw_mouse_ungrab();
            }
        } else {
            hw_mouse_grab();
        }
    }
}

/* -------------------------------------------------------------------------- */

static void hw_event_handle_window(SDL_WindowEvent *e)
{
    switch (e->event) {
        case SDL_WINDOWEVENT_RESIZED:
            hw_video_resize(0, 0);
            break;
        case SDL_WINDOWEVENT_EXPOSED:
            i_hw_video.update();
            break;
        case SDL_WINDOWEVENT_FOCUS_LOST:
            hw_mouse_ungrab();
            break;
        case SDL_WINDOWEVENT_FOCUS_GAINED:
            if (!hw_opt_nograbmouse) {
                hw_mouse_grab();
            }
            break;
        case SDL_WINDOWEVENT_MINIMIZED:
            hw_video_set_visible(false);
            break;
        case SDL_WINDOWEVENT_MAXIMIZED:
        case SDL_WINDOWEVENT_RESTORED:
            hw_video_set_visible(true);
            break;
        default:
            break;
    }
}

/* -------------------------------------------------------------------------- */

int main(int argc, char **argv)
{
    return main_1oom(argc, argv);
}

int hw_early_init(void)
{
    return 0;
}

int hw_init(void)
{
    log_message("SDL_Init: ");
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        log_message("FAILED\n");
        log_error("Failed to initialize video: %s\n", SDL_GetError());
        return 11;
    }
    if (opt_audio_enabled) {
        if (SDL_Init(SDL_INIT_AUDIO) < 0)
        {
            log_message("FAILED\n");
            log_error("Failed to initialize audio\n");
            return 12;
        }
        log_message("OK\n");
        if (hw_audio_init()) {
            log_error("Unable to set up sound.\n");
            return 13;
        }
    }
    build_key_xlat();
#ifdef IS_ANDROID
    hw_mouse_enabled = true;
#endif
    return 0;
}

void hw_shutdown(void)
{
    hw_audio_shutdown();
    hw_video_shutdown();
    log_message("SDL_Quit\n");
    SDL_Quit();
}

int hw_event_handle(void)
{
    SDL_Event e;

    SDL_PumpEvents();

    while (SDL_PollEvent(&e)) {
        switch (e.type) {
            case SDL_KEYDOWN:
                {
                    SDL_Keymod smod;
                    mookey_t key;
                    uint32_t mod = 0;
                    smod = e.key.keysym.mod;
                    key = key_xlat_scan[e.key.keysym.scancode];
                    if (smod & KMOD_ALT) { mod |= MOO_MOD_ALT; }
                    if (smod & KMOD_CTRL) { mod |= MOO_MOD_CTRL; }
                    key = kbd_translate_shiftx(key, smod & KMOD_SHIFT, smod & KMOD_CAPS);
                    kbd_add_keypress(key, mod);
                }
                break;
            case SDL_KEYUP:
                break;
            case SDL_MOUSEMOTION:
                if (hw_mouse_enabled) {
                    int x, y;
                    x = e.motion.x;
                    y = e.motion.y;
                    if (opt_aspect_ratio_correct) {
                        y = (y * 5 + 5) / 6;
                    }
                    mouse_set_xy_from_hw(x, y);
                }
                break;
            case SDL_MOUSEBUTTONDOWN:
            case SDL_MOUSEBUTTONUP:
                hw_mouse_button((int)(e.button.button), (e.button.state == SDL_PRESSED));
                break;
            case SDL_FINGERDOWN:
            case SDL_FINGERMOTION:
                {
                    int x, y;
                    x = e.tfinger.x * MOUSE_SCREEN_W;
                    y = e.tfinger.y * MOUSE_SCREEN_H;
                    mouse_set_xy_from_hw((int)x, (int)y);
                    if (e.type == SDL_FINGERDOWN) {
                        hw_mouse_button(SDL_BUTTON_LEFT, true);
                    }
                }
                break;
            case SDL_FINGERUP:
                hw_mouse_button(SDL_BUTTON_LEFT, false);
                break;
            case SDL_QUIT:
                exit(EXIT_SUCCESS);
                break;
            case SDL_WINDOWEVENT:
                if (e.window.windowID == hw_video_get_window_id()) {
                    hw_event_handle_window(&e.window);
                }
                break;
            default:
                break;
        }
    }

    i_hw_video.update();    /* FIXME: better way? */

    return 0;
}
