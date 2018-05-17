#include "config.h"

#include <stdio.h>
#include <stdlib.h>

#include <allegro.h>

#include "hw_internal.h"

#include "main.h"

/* -------------------------------------------------------------------------- */

const char *idstr_hw = "alleg4";

bool hw_mouse_enabled = true;
bool hw_use_mouse = true;

/* -------------------------------------------------------------------------- */

static mookey_t key_xlat[KEY_MAX];

static void build_key_xlat(void)
{
    memset(key_xlat, 0, sizeof(key_xlat));
    key_xlat[KEY_A] = MOO_KEY_a;
    key_xlat[KEY_B] = MOO_KEY_b;
    key_xlat[KEY_C] = MOO_KEY_c;
    key_xlat[KEY_D] = MOO_KEY_d;
    key_xlat[KEY_E] = MOO_KEY_e;
    key_xlat[KEY_F] = MOO_KEY_f;
    key_xlat[KEY_G] = MOO_KEY_g;
    key_xlat[KEY_H] = MOO_KEY_h;
    key_xlat[KEY_I] = MOO_KEY_i;
    key_xlat[KEY_J] = MOO_KEY_j;
    key_xlat[KEY_K] = MOO_KEY_k;
    key_xlat[KEY_L] = MOO_KEY_l;
    key_xlat[KEY_M] = MOO_KEY_m;
    key_xlat[KEY_N] = MOO_KEY_n;
    key_xlat[KEY_O] = MOO_KEY_o;
    key_xlat[KEY_P] = MOO_KEY_p;
    key_xlat[KEY_Q] = MOO_KEY_q;
    key_xlat[KEY_R] = MOO_KEY_r;
    key_xlat[KEY_S] = MOO_KEY_s;
    key_xlat[KEY_T] = MOO_KEY_t;
    key_xlat[KEY_U] = MOO_KEY_u;
    key_xlat[KEY_V] = MOO_KEY_v;
    key_xlat[KEY_W] = MOO_KEY_w;
    key_xlat[KEY_X] = MOO_KEY_x;
    key_xlat[KEY_Y] = MOO_KEY_y;
    key_xlat[KEY_Z] = MOO_KEY_z;
    key_xlat[KEY_0] = MOO_KEY_0;
    key_xlat[KEY_1] = MOO_KEY_1;
    key_xlat[KEY_2] = MOO_KEY_2;
    key_xlat[KEY_3] = MOO_KEY_3;
    key_xlat[KEY_4] = MOO_KEY_4;
    key_xlat[KEY_5] = MOO_KEY_5;
    key_xlat[KEY_6] = MOO_KEY_6;
    key_xlat[KEY_7] = MOO_KEY_7;
    key_xlat[KEY_8] = MOO_KEY_8;
    key_xlat[KEY_9] = MOO_KEY_9;
    key_xlat[KEY_0_PAD] = MOO_KEY_KP0;
    key_xlat[KEY_1_PAD] = MOO_KEY_KP1;
    key_xlat[KEY_2_PAD] = MOO_KEY_KP2;
    key_xlat[KEY_3_PAD] = MOO_KEY_KP3;
    key_xlat[KEY_4_PAD] = MOO_KEY_KP4;
    key_xlat[KEY_5_PAD] = MOO_KEY_KP5;
    key_xlat[KEY_6_PAD] = MOO_KEY_KP6;
    key_xlat[KEY_7_PAD] = MOO_KEY_KP7;
    key_xlat[KEY_8_PAD] = MOO_KEY_KP8;
    key_xlat[KEY_9_PAD] = MOO_KEY_KP9;
    key_xlat[KEY_F1] = MOO_KEY_F1;
    key_xlat[KEY_F2] = MOO_KEY_F2;
    key_xlat[KEY_F3] = MOO_KEY_F3;
    key_xlat[KEY_F4] = MOO_KEY_F4;
    key_xlat[KEY_F5] = MOO_KEY_F5;
    key_xlat[KEY_F6] = MOO_KEY_F6;
    key_xlat[KEY_F7] = MOO_KEY_F7;
    key_xlat[KEY_F8] = MOO_KEY_F8;
    key_xlat[KEY_F9] = MOO_KEY_F9;
    key_xlat[KEY_F10] = MOO_KEY_F10;
    key_xlat[KEY_F11] = MOO_KEY_F11;
    key_xlat[KEY_F12] = MOO_KEY_F12;
    key_xlat[KEY_ESC] = MOO_KEY_ESCAPE;
    key_xlat[KEY_TILDE] = MOO_KEY_BACKQUOTE;
    key_xlat[KEY_MINUS] = MOO_KEY_MINUS;
    key_xlat[KEY_EQUALS] = MOO_KEY_EQUALS;
    key_xlat[KEY_BACKSPACE] = MOO_KEY_BACKSPACE;
    key_xlat[KEY_TAB] = MOO_KEY_TAB;
    key_xlat[KEY_OPENBRACE] = MOO_KEY_LEFTBRACKET;
    key_xlat[KEY_CLOSEBRACE] = MOO_KEY_RIGHTBRACKET;
    key_xlat[KEY_ENTER] = MOO_KEY_RETURN;
    key_xlat[KEY_COLON] = MOO_KEY_COLON;
    key_xlat[KEY_QUOTE] = MOO_KEY_QUOTE;
    key_xlat[KEY_BACKSLASH] = MOO_KEY_BACKSLASH;
    /* KEY_BACKSLASH2 */
    key_xlat[KEY_COMMA] = MOO_KEY_COMMA;
    key_xlat[KEY_STOP] = MOO_KEY_PERIOD;
    key_xlat[KEY_SLASH] = MOO_KEY_SLASH;
    key_xlat[KEY_SPACE] = MOO_KEY_SPACE;
    key_xlat[KEY_INSERT] = MOO_KEY_INSERT;
    key_xlat[KEY_DEL] = MOO_KEY_DELETE;
    key_xlat[KEY_HOME] = MOO_KEY_HOME;
    key_xlat[KEY_END] = MOO_KEY_END;
    key_xlat[KEY_PGUP] = MOO_KEY_PAGEUP;
    key_xlat[KEY_PGDN] = MOO_KEY_PAGEDOWN;
    key_xlat[KEY_LEFT] = MOO_KEY_LEFT;
    key_xlat[KEY_RIGHT] = MOO_KEY_RIGHT;
    key_xlat[KEY_UP] = MOO_KEY_UP;
    key_xlat[KEY_DOWN] = MOO_KEY_DOWN;
    key_xlat[KEY_SLASH_PAD] = MOO_KEY_KP_DIVIDE;
    key_xlat[KEY_ASTERISK] = MOO_KEY_KP_MULTIPLY;
    key_xlat[KEY_MINUS_PAD] = MOO_KEY_KP_MINUS;
    key_xlat[KEY_PLUS_PAD] = MOO_KEY_KP_PLUS;
    key_xlat[KEY_DEL_PAD] = MOO_KEY_KP_PERIOD;
    key_xlat[KEY_ENTER_PAD] = MOO_KEY_KP_ENTER;
    key_xlat[KEY_PAUSE] = MOO_KEY_PAUSE;
    key_xlat[KEY_AT] = MOO_KEY_AT;
    key_xlat[KEY_EQUALS_PAD] = MOO_KEY_KP_EQUALS;
    key_xlat[KEY_BACKQUOTE] = MOO_KEY_BACKQUOTE;
    key_xlat[KEY_SEMICOLON] = MOO_KEY_SEMICOLON;
}

/* -------------------------------------------------------------------------- */

static volatile int close_button_pressed = 0;

static void close_button_handler(void)
{
    close_button_pressed = 1;
}

END_OF_STATIC_FUNCTION(close_button_handler)

/* -------------------------------------------------------------------------- */

int main(int argc, char **argv)
{
    return main_1oom(argc, argv);
}
END_OF_MAIN()

int hw_early_init(void)
{
    log_message_direct("allegro_init, version " ALLEGRO_VERSION_STR "\n");
    if (allegro_init()) {
        log_error("allegro_init failed!\n");
        return -1;
    }
    return 0;
}

int hw_init(void)
{
    if (install_keyboard() < 0) {
        log_error("install_keyboard failed!\n");
        return -1;
    }
    if (install_mouse() < 0) {
        log_error("install_mouse failed!\n");
        return -1;
    }
    enable_hardware_cursor();
    show_mouse(NULL);
    LOCK_VARIABLE(close_button_pressed);
    LOCK_FUNCTION(close_button_handler);
    set_close_button_callback(close_button_handler);

    if (hw_audio_init()) {
        return 12;
    }
    build_key_xlat();
    return 0;
}

void hw_shutdown(void)
{
    hw_audio_shutdown();
    hw_video_shutdown();
    log_message_direct("allegro_exit\n");
    allegro_exit();
}

int hw_event_handle(void)
{
    if (close_button_pressed) {
        exit(EXIT_SUCCESS);
    }
    if (keyboard_needs_poll()) {
        poll_keyboard();
    }
    while (keypressed()) {
        int k, smod;
        k = readkey();
        smod = key_shifts;
        mookey_t key;
        uint32_t mod;
        mod = 0;
        if (smod & KB_ALT_FLAG) { mod |= MOO_MOD_ALT; }
        if (smod & KB_CTRL_FLAG) { mod |= MOO_MOD_CTRL; }
        key = key_xlat[(k >> 8)];
        key = kbd_translate_shiftx(key, smod & KB_SHIFT_FLAG, smod & KB_CAPSLOCK_FLAG);
        kbd_add_keypress(key, mod);
    }
    if (mouse_needs_poll()) {
        poll_mouse();
    }
    mouse_set_xy_from_hw(mouse_x, mouse_y);
    if (hw_mouse_enabled) {
        int b = mouse_buttons;
        if (mouse_b & 1) {
            b |= MOUSE_BUTTON_MASK_LEFT;
        } else {
            b &= ~MOUSE_BUTTON_MASK_LEFT;
        }
        if (mouse_b & 2) {
            b |= MOUSE_BUTTON_MASK_RIGHT;
        } else {
            b &= ~MOUSE_BUTTON_MASK_RIGHT;
        }
        mouse_set_buttons_from_hw(b);
    }
    return 0;
}
