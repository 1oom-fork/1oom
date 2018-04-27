#include "config.h"

#include <stdlib.h>

#include "hw.h"
#include "kbd.h"
#include "log.h"
#include "types.h"

/* -------------------------------------------------------------------------- */

static const char key_shiftxform[128] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10,
    11, 12, 13, 14, 15, 16, 17, 18, 19, 20,
    21, 22, 23, 24, 25, 26, 27, 28, 29, 30,
    31, ' ', '!', '"', '#', '$', '%', '&',
    '"', // shift-'
    '(', ')', '*', '+',
    '<', // shift-,
    '_', // shift--
    '>', // shift-.
    '?', // shift-/
    ')', // shift-0
    '!', // shift-1
    '@', // shift-2
    '#', // shift-3
    '$', // shift-4
    '%', // shift-5
    '^', // shift-6
    '&', // shift-7
    '*', // shift-8
    '(', // shift-9
    ':',
    ':', // shift-;
    '<',
    '+', // shift-=
    '>', '?', '@',
    'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n',
    'o', 'p', 'q', 'r', 's', 't', 'u', 'v', 'w', 'x', 'y', 'z',
    '{', '|', '}', '"', '_', '~',
    'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N',
    'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z',
    '{', '|', '}', '~', 127
};


#define KBD_BUFSIZE 8
static struct {
    bool full;
    int head;
    int tail;
    uint32_t buf[KBD_BUFSIZE];
} kbd = { 0 };

/* -------------------------------------------------------------------------- */

mookey_t kbd_translate_shiftx(mookey_t key, bool shift, bool caps)
{
    if (caps && (key >= MOO_KEY_a) && (key <= MOO_KEY_z)) {
        key -= MOO_KEY_a - MOO_KEY_A;
    }
    if (shift && (key > 0) && (key < 128)) {
        return key_shiftxform[key];
    }
    return key;
}

void kbd_add_keypress(mookey_t key, uint32_t mod)
{
    if ((mod & MOO_MOD_CTRL) && !(mod & MOO_MOD_ALT)) {
        if (key == MOO_KEY_F10) {
            hw_mouse_toggle_grab();
            return;
        } else if (key == MOO_KEY_RIGHTBRACE) {
            hw_audio_music_volume(opt_music_volume + 4);
            return;
        } else if (key == MOO_KEY_RIGHTBRACKET) {
            hw_audio_sfx_volume(opt_sfx_volume + 4);
            return;
        } else if (key == MOO_KEY_LEFTBRACE) {
            hw_audio_music_volume(opt_music_volume - 4);
            return;
        } else if (key == MOO_KEY_LEFTBRACKET) {
            hw_audio_sfx_volume(opt_sfx_volume - 4);
            return;
        } else if (key == MOO_KEY_ESCAPE) {
            log_message("Got Ctrl-ESC, quitting now\n");
            exit(EXIT_SUCCESS);
        }
    } else if ((mod & MOO_MOD_ALT) && !(mod & MOO_MOD_CTRL)) {
        if (key == MOO_KEY_RETURN) {
            if (hw_video_toggle_fullscreen() < 0) {
                log_message("FS toggle failure, quitting now\n");
                exit(EXIT_FAILURE);
            }
            return;
        }
    }
    if (key == MOO_KEY_UNKNOWN) {
        return;
    }
    uint32_t value = ((uint32_t)key) | mod;
    if (kbd.full) {
        log_warning("kbd: full while inserting 0x%x\n", value);
    } else {
        kbd.buf[kbd.head] = value;
        if (++kbd.head == KBD_BUFSIZE) { kbd.head = 0; }
        if (kbd.head == kbd.tail) {
            kbd.full = true;
        }
    }
}

bool kbd_have_keypress(void)
{
    return kbd.full || (kbd.head != kbd.tail);
}

uint32_t kbd_get_keypress(void)
{
    uint32_t key = MOO_KEY_UNKNOWN;
    if (kbd_have_keypress()) {
        key = kbd.buf[kbd.tail];
        if (++kbd.tail == KBD_BUFSIZE) { kbd.tail = 0; }
        kbd.full = false;
    }
    return key;
}
