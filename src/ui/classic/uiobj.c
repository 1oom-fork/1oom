#include "config.h"

#include <string.h>

#include "uiobj.h"
#include "comp.h"
#include "game_types.h"
#include "hw.h"
#include "kbd.h"
#include "lbxfont.h"
#include "lbxgfx.h"
#include "log.h"
#include "mouse.h"
#include "types.h"
#include "uicursor.h"
#include "uidefs.h"
#include "uidelay.h"
#include "uidraw.h"
#include "uifix.h"
#include "uihelp.h"
#include "uipal.h"

/* -------------------------------------------------------------------------- */

/*
    WASBUG? MOO1 allocs 0x1650 bytes fitting 150 which is not always enough.
    Absolute max is planets + orbits + fleets + transports + some buttons.
    This is overkill for actual gameplay but we are not limited by 1993 memory sizes.
*/
#define UIOBJ_MAX   (PLANETS_MAX * 7 + FLEET_ENROUTE_MAX + TRANSPORT_MAX + 32)

#define UIOBJ_OFFSCREEN (((VGABUF_W > VGABUF_H) ? VGABUF_W : VGABUF_H) * vgabuf_scale + 100)

typedef enum {
    UIOBJ_TYPE_BUTTON = 0,
    UIOBJ_TYPE_TOGGLE = 1,
    UIOBJ_TYPE_SET = 2,
    UIOBJ_TYPE_SETVAL = 3,
    UIOBJ_TYPE_TEXTINPUT = 4,
    UIOBJ_TYPE_SLIDER = 6,
    UIOBJ_TYPE_MOUSEAREA = 7,
    UIOBJ_TYPE_ALTSTR = 8,
    UIOBJ_TYPE_T9 = 9,
    UIOBJ_TYPE_TEXTLINE = 0xa,
    UIOBJ_TYPE_SCROLLAREA = 0xb,
} uiobj_type_t;

typedef struct uiobj_s {
    int scale;
    /*00*/ uint16_t x0;
    /*02*/ uint16_t y0;
    /*04*/ uint16_t x1;    /* inclusive */
    /*06*/ uint16_t y1;    /* inclusive */
    /* 12 types
        t0..3: buttons with gfx (and optional text) with different highlight conditions
        t1: toggle
        t2: set1
        t3: setval
        t4: textinput
        t6: slider
        t7: mousearea or inputkey
        t8: altstr
        ta: text line
        tb: scroll area
    */
    /*08*/ uiobj_type_t type;
    /*0a*/ int16_t helpid;  /* unused */
    /*1a*/ int16_t *vptr;
    /*24*/ uint32_t key;
    union {
        struct {
            /*0c*/ uint16_t fontnum; /* t1..3? */
            /*0e*/ uint16_t fonta2; /* t1..3? */
            /*16*/ const char *str;
            /*18*/ int16_t z18; /* t3:uiobji? */
            /*1c*/ bool indep;  /* from lbxgfx offs 0x10 */
            /*20*/ uint8_t *lbxdata;
        } t0; /* t{0..3} */
        struct {
            /*0c*/ uint16_t fontnum;
            /*0e*/ uint16_t fonta2;
            /*14*/ uint16_t fonta4;
            /*16*/ char *buf;
            /*1a*/ uint8_t rectcolor;
            /*1c*/ bool align_right;
            /*1e*/ uint16_t z1e;    /* bool? */
            /*20*/ uint16_t max_chars;
            /*22*/ const uint8_t *colortbl;
        } t4;
        struct {
            /*16*/ uint16_t fmin;
            /*18*/ uint16_t fmax;
            /*1c*/ uint16_t vmin;
            /*1e*/ uint16_t vmax;
            /*20*/ bool vertical;
        } t6;
        struct {
            /*16*/ const char *str;
            /*18*/ uint16_t pos;
            /*1a*/ uint16_t len;
        } t8;
        struct {
            /*16*/ uiobj_id_t uiobji;
            /*18*/ int16_t z18;
        } t9;
        struct {
            /*0c*/ uint16_t fontnum;
            /*0e*/ uint16_t fonta2;
            /*10*/ uint16_t subtype;
            /*12*/ bool z12;
            /*14*/ uint16_t fonta2b;
            /*16*/ const char *str;
            /*18*/ int16_t z18;
            /*1c..22 are subtype specific parameters */
            /*1c: used as offs and value, determined by "z < 0x100"! adding extra var here for sanity */
            /*1c*/ uint8_t *sp0p;
            /*1c*/ uint16_t sp0v;
            /*1e*/ uint16_t sp1;
            /*20*/ uint16_t sp2;
            /*22*/ uint16_t sp3;
        } ta;
        struct {
            /*18*/ uint16_t xdiv;
            /*1a*/ uint16_t ydiv;
            /*1c*/ int16_t *xptr;
            /*1e*/ int16_t *yptr;
        } tb;
    };
} uiobj_t;

/* -------------------------------------------------------------------------- */

static uiobj_id_t uiobj_table_num = 0;
static uiobj_id_t uiobj_table_num_old = 0;
static uiobj_id_t uiobj_focus_oi = UIOBJI_ESC;
static uiobj_id_t uiobj_clicked_oi = UIOBJI_NONE;
static int uiobj_xoff = 1;
static int uiobj_yoff = -1;
static uint16_t uiobj_hmm3_fonta4 = 0;
static int16_t uiobj_mouseoff = 0;
static int16_t uiobj_handle_downcount = 0;
static uiobj_id_t uiobj_kbd_alt_oi = UIOBJI_NONE;
static uint16_t uiobj_delay = 2;
static int16_t uiobj_help_id = -1;
static int16_t uiobj_hmm8 = 1;
static bool uiobj_flag_select_list_active = false;
static bool uiobj_flag_select_list_multipage = false;
static int16_t uiobj_kbd_movey = -1;
static bool uiobj_flag_skip_delay = false;

static bool uiobj_flag_have_cb = false;
static void (*uiobj_callback)(void *) = NULL;
static void *uiobj_cbdata = NULL;

static uiobj_t uiobj_tbl[UIOBJ_MAX];

/* -------------------------------------------------------------------------- */

#define UIOBJI_ALLOC()  uiobj_table_num++

#define SX0(p)  ((p)->x0 * (p)->scale)
#define SY0(p)  ((p)->y0 * (p)->scale)
#define SX1(p)  ((p)->x1 * (p)->scale)
#define SY1(p)  ((p)->y1 * (p)->scale)

static inline int16_t hmmdiv2(int16_t v)
{
    --v;
    if (v < 0) { ++v; }
    return v / 2;
}

static int smidx(const uiobj_t *p)
{
    return p->x0 + (p->x1 - p->x0) / 2;
}

static int smidy(const uiobj_t *p)
{
    return p->y0 + (p->y1 - p->y0) / 2;
}

static int ssmidx(const uiobj_t *p)
{
    return SX0(p) + (SX1(p) - SX0(p)) / 2;
}

static int ssmidy(const uiobj_t *p)
{
    return SY0(p) + (SY1(p) - SY0(p)) / 2;
}

static int smidtexty(const uiobj_t *p)
{
    return smidy(p) - hmmdiv2(lbxfont_get_height());
}

static inline bool uiobj_is_at_xy(const uiobj_t *p, int x, int y)
{
    x += uiobj_mouseoff;
    y += uiobj_mouseoff;
    if ((x < SX0(p)) || (x > SX1(p)) || (y < SY0(p)) || (y > SY1(p))) {
        return false;
    }
    return true;
}

static void uiobj_handle_t03_cond(uiobj_t *p, bool cond)
{
    if (cond) {
        lbxgfx_set_frame_0(p->t0.lbxdata);
        lbxgfx_draw_frame(p->x0, p->y0, p->t0.lbxdata);
        lbxfont_select(p->t0.fontnum, p->t0.fonta2, 0, 0);
        lbxfont_print_str_center(smidx(p), smidtexty(p), p->t0.str);
    } else {
        if (p->t0.indep == 0) {
            lbxgfx_set_frame_0(p->t0.lbxdata);
            lbxgfx_draw_frame(p->x0, p->y0, p->t0.lbxdata);
        } else {
            lbxgfx_set_new_frame(p->t0.lbxdata, 1);
        }
        lbxgfx_draw_frame(p->x0, p->y0, p->t0.lbxdata);
        lbxfont_select(p->t0.fontnum, p->t0.fonta2, 0, 0);
        lbxfont_print_str_center(smidx(p) + uiobj_xoff, smidtexty(p) + uiobj_yoff, p->t0.str);
    }
}

static void uiobj_handle_t4_sub2(uiobj_t *p, uint16_t len, uint16_t a4, const char *str)
{
    char strbuf[64];
    int16_t si, va;
    si = a4;
    ui_delay_prepare();
    strcpy(strbuf, str);
    uiobj_do_callback();
    /*ve = p->x1 - p->x0;*/
    lbxfont_select(p->t4.fontnum, p->t4.fonta2, p->t4.fonta4, 0);
    va = lbxfont_get_height() - 1;
    if (p->t4.rectcolor != 0) {
        vgabuf_fill_rect(p->x0, p->y0, p->x1, p->y1, p->t4.rectcolor);
    }
    if (p->t4.z1e == 0) {
        uint16_t l, w, x, vc;
        char c;
        c = strbuf[len];
        strbuf[len] = 0;
        x = lbxfont_calc_str_width(strbuf) + p->x0;
        strbuf[len] = c;
        w = lbxfont_get_char_w(c ? c : ' ');
        if ((si > 0) && (si <= va)) {
            vc = p->y0 + va;
            l = 0;
            while (si > 0) {
                vgabuf_draw_line(x, vc - si + 1, x + w + 1, vc - si + 1, p->t4.colortbl[l]);
                ++l;
                --si;
            }
        } else if (si != 0) {
            si = va - (si - va);
            l = 0;
            while (si > 0) {
                vgabuf_draw_line(x, p->y0 + si - 1, x + w + 1, p->y0 + si - 1, p->t4.colortbl[va - l - 1]);
                ++l;
                --si;
            }
        }
    }
    lbxfont_select_subcolors_13not1();
    lbxfont_print_str_normal(p->x0, p->y0, strbuf);
    ui_palette_set_n();
    uiobj_finish_frame();
    ui_delay_ticks_or_click(uiobj_delay);
}

static void uiobj_handle_t4_sub1(uiobj_t *p)
{
    uint16_t len, pos, max_chars, w, fonth, animpos;
    mookey_t key = MOO_KEY_UNKNOWN;
    bool flag_mouse_button = false, flag_got_first = false;
    char strbuf[64];

    while (mouse_buttons) {
        hw_event_handle();
        uiobj_do_callback();
    }

    animpos = 0;
    max_chars = p->t4.max_chars;
    w = p->x1 - p->x0;
    lbxfont_select(p->t4.fontnum, p->t4.fonta2, p->t4.fonta4, 0);
    strcpy(strbuf, p->t4.buf);
    len = strlen(strbuf);
    if (lbxfont_calc_str_width(strbuf) > w) {
        if (len != 0) {
            len = 0;
            strbuf[len] = '\0';
        }
    }
    pos = len;
    if (pos >= max_chars) {
        pos = max_chars;
    }
    strcpy(p->t4.buf, strbuf);
    fonth = lbxfont_get_height();
    uiobj_handle_t4_sub2(p, pos, animpos, strbuf);
    while ((key != MOO_KEY_RETURN) && (!flag_mouse_button)) {
        bool flag_ok;
        while (!(kbd_have_keypress() || flag_mouse_button)) {
            hw_event_handle();
            if ((1/*mouse_flag_initialized*/) && (mouse_buttons || (mouse_getclear_click_hw() != 0))) {
                flag_mouse_button = true;
                break;
            } else {
                ++animpos;
                if (((fonth << 1) - 1) < animpos) {
                    animpos = 0;
                }
                uiobj_handle_t4_sub2(p, pos, animpos, strbuf);
            }
        }
        if (flag_mouse_button) {
            break;
        }
        key = KBD_GET_KEY(kbd_get_keypress());
        switch (key) {
            case MOO_KEY_BACKSPACE:
                if (!flag_got_first) {
                    strbuf[0] = '\0';
                    len = 0;
                    pos = 0;
                    animpos = 0;
                    flag_got_first = true;
                } else {
                    if (len > 0) {
                        if (pos >= len) {
                            --len;
                            strbuf[len] = '\0';
                            --pos;
                            animpos = 0;
                        } else if (pos > 0) {
                            for (int i = pos; i < len; ++i) {
                                strbuf[i - 1] = strbuf[i];
                            }
                            --len;
                            --pos;
                        }
                    }
                }
                animpos = 0;
                strbuf[len] = '\0';
                break;
            case MOO_KEY_DELETE:
                if ((len > 0) && (pos < len)) {
                    for (int i = pos; i < len; ++i) {
                        strbuf[i] = strbuf[i + 1];
                    }
                    --len;
                    animpos = 0;
                    strbuf[len] = '\0';
                }
                break;
            case MOO_KEY_LEFT:
                flag_got_first = true;
                if (pos > 0) {
                    --pos;
                    animpos = 0;
                }
                break;
            case MOO_KEY_RIGHT:
                if ((pos < max_chars) && (pos < len)) {
                    ++pos;
                    animpos = 0;
                    if (pos >= len) {
                        strbuf[len] = ' ';
                        strbuf[len + 1] = '\0';
                        if ((pos >= max_chars) || (lbxfont_calc_str_width(strbuf) > w)) {
                            --pos;
                        }
                        strbuf[len] = '\0';
                    }
                }
                break;
            default:
                flag_ok = false;
                if ((key >= MOO_KEY_a) && (key <= MOO_KEY_z)) {
                    key -= 0x20;    /* az -> AZ */
                }
                if (0
                  || ((key >= 'A') && (key < ']'))
                  || ((key >= '.') && (key < ';'))
                  || (key == ' ') || (key == '-')
                ) {
                    flag_ok = true;
                }
                if (flag_ok) {
                    flag_got_first = true;
                    strbuf[len] = key;
                    strbuf[len + 1] = '\0';
                    if ((len < max_chars) && (lbxfont_calc_str_width(strbuf) <= w)) {
                        strbuf[len] = '\0';
                        if (pos < len) {
                            for (int i = len; i > pos; --i) {
                                strbuf[i] = strbuf[i - 1];
                            }
                            ++len;
                            strbuf[pos] = key;
                            ++pos;
                        } else {
                            strbuf[len] = key;
                            ++len;
                            strbuf[len] = ' ';
                            strbuf[len + 1] = '\0';
                            if ((len < max_chars) && (lbxfont_calc_str_width(strbuf) <= w)) {
                                ++pos;
                            }
                        }
                        strbuf[len] = '\0';
                        animpos = 0;
                    } else {
                        strbuf[len] = '\0';
                    }
                }
                break;
        }
        uiobj_handle_t4_sub2(p, pos, animpos, strbuf);
    }
    strcpy(p->t4.buf, strbuf);
    if (flag_mouse_button) /*&& (mouse_flag_initialized)*/ {
        while (mouse_buttons) {
            hw_event_handle();
        }
        mouse_getclear_click_hw();
        mouse_getclear_click_sw();
    }
    /* TODO ui_cursor_erase_front(); */
    uiobj_focus_oi = UIOBJI_ESC;
}

static void uiobj_handle_t6_slider_input(uiobj_t *p)
{
    uint16_t sliderval, slideroff, di;
    if (p->t6.vertical == false) {
        di = mouse_get_x() + uiobj_mouseoff;
        slideroff = ((p->t6.vmax - p->t6.vmin) * (di - SX0(p))) / (SX1(p) - SX0(p));
        if (SX1(p) <= di) {
            sliderval = p->t6.vmax;
        } else if (SX0(p) >= di) {
            sliderval = p->t6.vmin;
        } else {
            sliderval = p->t6.vmin + slideroff;
        }
    } else {
        di = mouse_get_y() + uiobj_mouseoff;
        slideroff = ((p->t6.vmax - p->t6.vmin) * (SY1(p) - di)) / (SY1(p) - SY0(p));
        if (SY1(p) <= di) {
            sliderval = p->t6.vmin;
        } else if (SY0(p) >= di) {
            sliderval = p->t6.vmax;
        } else {
            sliderval = slideroff; /* bug? */
        }
    }
    if (p->t6.fmin > sliderval) {
        sliderval = p->t6.fmin;
    }
    if (p->t6.fmax < sliderval) {
        sliderval = p->t6.fmax;
    }
    *p->vptr = sliderval;
}

static void uiobj_handle_ta_sub1(int x0, int y0, int x1, int y1, uint16_t subtype, uint8_t *p0p, uint16_t p0v, uint16_t p1, uint16_t p2, uint16_t p3)
{
    switch (subtype) {
        case 1:
            vgabuf_fill_rect(x0, y0, x1, y1, p0v);
            break;
        case 3:
            p0v = 0;
            /* fall through */
        case 0xf:
            lbxgfx_apply_colortable(x0, y0, x1, y1, p0v);
            break;
        case 7:
            ui_draw_box_fill(x0, y0, x1, y1, p0p, p0v, p1, p2, p3);
            break;
        case 0xd:
            ui_draw_box_grain(x0, y0, x1, y1, p0v, p1, p3);
            break;
        default:
            break;
    }
}

/* not a function in MOO1 but part of uiobj_handle_objects */
static inline void uiobj_handle_objects_sub1(uiobj_id_t oi)
{
    uiobj_t *p = &uiobj_tbl[oi];
    switch (p->type) {
        case UIOBJ_TYPE_BUTTON:
            uiobj_handle_t03_cond(p, true);
            break;
        case UIOBJ_TYPE_TOGGLE:
            uiobj_handle_t03_cond(p, *p->vptr == 0);
            break;
        case UIOBJ_TYPE_SET:
            uiobj_handle_t03_cond(p, *p->vptr == 0);
            break;
        case UIOBJ_TYPE_SETVAL:
            uiobj_handle_t03_cond(p, *p->vptr != p->t0.z18);
            break;
        case UIOBJ_TYPE_TEXTLINE:
            lbxfont_select(p->ta.fontnum, p->ta.fonta2, uiobj_hmm3_fonta4, 0);
            if (*p->vptr != p->ta.z18) {
                if (!p->ta.z12) {
                    /* ?? what is the point in this second call? */
                    lbxfont_select(p->ta.fontnum, p->ta.fonta2b, uiobj_hmm3_fonta4, 0);
                }
                /*19ca3*/
                lbxfont_print_str_normal(p->x0, p->y0 + 1, p->ta.str);
            } else {
                int16_t gap_h, char_h;
                gap_h = lbxfont_get_gap_h();
                if (gap_h < 0) { ++gap_h; }
                gap_h /= 2;
                if (gap_h == 0) {
                    gap_h = 1;
                }
                char_h = lbxfont_get_height();
                /*19ce2*/
                uiobj_handle_ta_sub1(p->x0 - 1, p->y0 - gap_h + 1, p->x1, p->y0 + char_h + 1, p->ta.subtype, p->ta.sp0p, p->ta.sp0v, p->ta.sp1, p->ta.sp2, p->ta.sp3);
                lbxfont_print_str_normal(p->x0, p->y0 + 1, p->ta.str);
            }
            break;
        case UIOBJ_TYPE_TEXTINPUT:
            if (uiobj_focus_oi != oi) {
                lbxfont_select(p->t4.fontnum, p->t4.fonta2, p->t4.fonta4, 0);
                vgabuf_fill_rect(p->x0, p->y0, p->x1, p->y1, p->t4.rectcolor);
                if (!p->t4.align_right) {
                    lbxfont_print_str_normal(p->x0, p->y0, p->t4.buf);
                } else {
                    lbxfont_print_str_right(p->x1, p->y0, p->t4.buf);
                }
            }
            break;
        case UIOBJ_TYPE_SLIDER:
            {
                uint16_t v = *p->vptr;
                if (p->t6.fmin > v) {
                    v = p->t6.fmin;
                }
                if (p->t6.fmax < v) {
                    v = p->t6.fmax;
                }
                *p->vptr = v;
            }
            break;
        default:
            break;
    }
}

static void uiobj_handle_click(uiobj_id_t oi, bool in_focus)
{
    uiobj_t *p = &uiobj_tbl[oi];
    switch (p->type) {
        case UIOBJ_TYPE_BUTTON:
            uiobj_handle_t03_cond(p, !in_focus);
            break;
        case UIOBJ_TYPE_TOGGLE:
            uiobj_handle_t03_cond(p, (!in_focus) || (*p->vptr == 1));
            break;
        case UIOBJ_TYPE_SET:
            uiobj_handle_t03_cond(p, (!in_focus) && (*p->vptr == 0));
            break;
        case UIOBJ_TYPE_SETVAL:
            if (!in_focus) {
                *p->vptr = UIOBJI_INVALID; /* TODO or other 0xfc18? */
            } else {
                *p->vptr = p->t0.z18;
            }
            uiobj_handle_t03_cond(p, *p->vptr != p->t0.z18);
            break;
        case UIOBJ_TYPE_TEXTLINE:
            if (!in_focus) {
                *p->vptr = 0;
            } else if (p->ta.z12) {
                *p->vptr = p->ta.z18;
            }
            lbxfont_select(p->ta.fontnum, p->ta.fonta2, uiobj_hmm3_fonta4, 0);
            if (*p->vptr != p->ta.z18) {
                if (p->ta.z12) {
                    lbxfont_print_str_normal(p->x0, p->y0, p->ta.str);
                } else {
                    lbxfont_select(p->ta.fontnum, p->ta.fonta2b, uiobj_hmm3_fonta4, 0);
                    lbxfont_print_str_normal(p->x0, p->y0 + 1, p->ta.str);
                    lbxfont_select_subcolors_0();
                }
            } else {
                int16_t char_h, gap_h;
                gap_h = lbxfont_get_gap_h();
                if (gap_h < 0) { ++gap_h; }
                gap_h /= 2;
                if (gap_h == 0) {
                    gap_h = 1;
                }
                char_h = lbxfont_get_height();
                uiobj_handle_ta_sub1(p->x0 - 1, p->y0 - gap_h + 1, p->x1, p->y0 + char_h + 1, p->ta.subtype, p->ta.sp0p, p->ta.sp0v, p->ta.sp1, p->ta.sp2, p->ta.sp3);
                lbxfont_print_str_normal(p->x0, p->y0 + 1, p->ta.str);
            }
            break;
        case UIOBJ_TYPE_SCROLLAREA:
            if (in_focus) {
                *p->tb.xptr = (mouse_get_x() - p->x0) / p->tb.xdiv;
                *p->tb.yptr = (mouse_get_y() - p->y0) / p->tb.ydiv;
            }
            break;
        case UIOBJ_TYPE_SLIDER:
            if (in_focus) {
                uiobj_handle_t6_slider_input(p);
            }
            break;
        case UIOBJ_TYPE_T9:
            if (in_focus) {
                *p->vptr = p->t9.z18;
            }
            break;
        case UIOBJ_TYPE_TEXTINPUT:
            uiobj_handle_t4_sub1(p);
            break;
        default:
            break;
    }
}

static uiobj_id_t uiobj_kbd_dir_key_dy_list(int diry)
{
    uiobj_id_t oi2 = uiobj_at_cursor();
    uiobj_id_t oi = oi2;
    uiobj_t *p;
    if (oi != UIOBJI_NONE) {
        if (diry == 1) {
            while ((++oi < (uiobj_table_num - 1)) && (uiobj_tbl[oi].type == UIOBJ_TYPE_TEXTLINE)) {
                if (uiobj_tbl[oi].ta.z12) {
                    break;
                }
            }
            if (!((oi < (uiobj_table_num - 1)) && (uiobj_tbl[oi].type == UIOBJ_TYPE_TEXTLINE))) {
                if (uiobj_flag_select_list_multipage) {
                    oi = oi2;
                    uiobj_kbd_movey = 1;
                } else {
                    oi = UIOBJI_NONE;
                    while (oi < uiobj_table_num) {
                        ++oi;
                        if (/*not tested in MOO1!*/(uiobj_tbl[oi].type == UIOBJ_TYPE_TEXTLINE) && uiobj_tbl[oi].ta.z12) {
                            break;
                        }
                    }
                    if (oi >= uiobj_table_num) {
                        oi = oi2;
                    } else {
                        oi = oi2;
                        uiobj_kbd_movey = 1;
                    }
                }
            }
        } else {
            if (uiobj_flag_select_list_multipage && (oi == 1)) {
                uiobj_kbd_movey = -1;
                oi = UIOBJI_1;
            } else {
                if (oi > UIOBJI_1) {
                    --oi;
                } else {
                    oi = uiobj_table_num - 1 - 1;
                }
                while (oi && (uiobj_tbl[oi].type != UIOBJ_TYPE_TEXTLINE)) {
                    --oi;
                }
                while (oi && /*not tested in MOO1!*/(uiobj_tbl[oi].type == UIOBJ_TYPE_TEXTLINE) && !uiobj_tbl[oi].ta.z12) {
                    --oi;
                }
                if (oi <= UIOBJI_NONE) {
                    if (uiobj_flag_select_list_multipage) {
                        uiobj_kbd_movey = -1;
                        oi = UIOBJI_1;
                    } else {
                        oi = uiobj_table_num - 1 - 1;
                        while (oi && /*not tested in MOO1!*/(uiobj_tbl[oi].type == UIOBJ_TYPE_TEXTLINE) && uiobj_tbl[oi].ta.z12) {
                            --oi;
                        }
                        while (oi && /*not tested in MOO1!*/(uiobj_tbl[oi].type == UIOBJ_TYPE_TEXTLINE) && !uiobj_tbl[oi].ta.z12) {
                            --oi;
                        }
                        if (oi == UIOBJI_NONE) {
                            oi = oi2;
                        }
                    }
                }
            }
        }
    } else {
        p = &uiobj_tbl[1];
        if (p->vptr && (*p->vptr >= 0)) {
            oi2 = *p->vptr + 1;
            if (oi2 >= uiobj_table_num) {
                oi2 = UIOBJI_NONE;
            }
            oi = oi2;
            if (diry == 1) {
                while ((++oi < (uiobj_table_num - 1)) && (uiobj_tbl[oi].type == UIOBJ_TYPE_TEXTLINE)) {
                    if (uiobj_tbl[oi].ta.z12) {
                        break;
                    }
                }
                if (!((oi < uiobj_table_num) && (uiobj_tbl[oi].type == UIOBJ_TYPE_TEXTLINE))) {
                    if (uiobj_flag_select_list_multipage) {
                        uiobj_kbd_movey = 1;
                    } else if (oi < uiobj_table_num) {
                        oi = 1;
                        while (oi && /*not tested in MOO1!*/(uiobj_tbl[oi].type == UIOBJ_TYPE_TEXTLINE) && !uiobj_tbl[oi].ta.z12) {
                            ++oi;
                        }
                        if (oi >= uiobj_table_num) {
                            oi = oi2;
                        }
                    }
                }
            } else {
                if ((oi == UIOBJI_1) && uiobj_flag_select_list_multipage) {
                    uiobj_kbd_movey = -1;
                } else {
                    if (oi <= UIOBJI_1) {
                        oi = uiobj_table_num - 1 - 1;
                    } else {
                        --oi;
                    }
                    while (oi && /*not tested in MOO1!*/(uiobj_tbl[oi].type == UIOBJ_TYPE_TEXTLINE) && !uiobj_tbl[oi].ta.z12) {
                        --oi;
                    }
                    if (oi == UIOBJI_NONE) {
                        oi = uiobj_table_num - 1 - 1;
                        while (oi && /*not tested in MOO1!*/(uiobj_tbl[oi].type == UIOBJ_TYPE_TEXTLINE) && !uiobj_tbl[oi].ta.z12) {
                            --oi;
                        }
                        if (oi == UIOBJI_NONE) {
                            oi = oi2;
                        }
                    }
                }
            }
        } else {
            for (oi = UIOBJI_1; oi < uiobj_table_num; ++oi) {
                if (/*not tested in MOO1!*/(uiobj_tbl[oi].type == UIOBJ_TYPE_TEXTLINE) && uiobj_tbl[oi].ta.z12) {
                    break;
                }
            }
            if (oi >= uiobj_table_num) {
                oi = UIOBJI_NONE;
            }
        }
    }
    if ((oi < 0) || (oi >= uiobj_table_num)) {
        oi = UIOBJI_NONE;
    }
    if (oi > 0) {
        p = &uiobj_tbl[oi];
        mouse_stored_x = ssmidx(p);
        mouse_stored_y = ssmidy(p);
        if ((mouse_get_x() != mouse_stored_x) || (mouse_get_y() != mouse_stored_y)) {
            ui_cursor_update_gfx_i(mouse_stored_x, mouse_stored_y);
            uiobj_mouseoff = ui_cursor_mouseoff;
            mouse_stored_x -= uiobj_mouseoff;
            mouse_stored_y -= uiobj_mouseoff;
            ui_cursor_erase_front();
            ui_cursor_store_bg_front(mouse_stored_x, mouse_stored_y);
            ui_cursor_draw_front(mouse_stored_x, mouse_stored_y);
            /* TODO hw_redraw */
            mouse_set_xy(mouse_stored_x, mouse_stored_y);
            if (p->type == UIOBJ_TYPE_TEXTLINE) {
                *p->vptr = p->ta.z18;
            }
        }
    }
    return oi;
}

static inline bool uiobj_kbd_dir_obj_ok(const uiobj_t *p)
{
    if (ui_qol_cursor_nav_all_obj) {
        if (p->x0 == UIOBJ_OFFSCREEN) {
            return false;
        }
    } else {
        if (p->key != MOO_KEY_UNKNOWN) {
            return false;
        }
    }
    return ((p->type < UIOBJ_TYPE_SCROLLAREA) && ((p->type != UIOBJ_TYPE_TEXTLINE) || p->ta.z12));
}

static uiobj_id_t uiobj_kbd_dir_key_dxdy(int dirx, int diry, uiobj_id_t oi2, int mx, int my)
{
    int dx = UIOBJ_OFFSCREEN, dy = UIOBJ_OFFSCREEN;
    int slope = UIOBJ_OFFSCREEN;
    int mind = UIOBJ_OFFSCREEN * UIOBJ_OFFSCREEN;
    int dist;
    uiobj_id_t oi = oi2;
    uiobj_t *p;
    if (ui_fix_cursor_nav_offset) {
        mx += ui_cursor_mouseoff;
        my += ui_cursor_mouseoff;
    }
    {
        bool flag_found = false;
        for (uiobj_id_t i = UIOBJI_1; i < uiobj_table_num; ++i) {
            p = &uiobj_tbl[i];
            if (uiobj_kbd_dir_obj_ok(p)) {
                flag_found = true;
                break;
            }
        }
        if (!flag_found) {
            return UIOBJI_NONE;
        }
    }
    if ((diry != 0) && (dirx == 0)) {
        for (uiobj_id_t i = UIOBJI_1; i < uiobj_table_num; ++i) {
            if (i == oi2) {
                if (i != (uiobj_table_num - 1)) {
                    ++i;
                } else {
                    break;
                }
            }
            p = &uiobj_tbl[i];
            if (uiobj_kbd_dir_obj_ok(p)) {
                dy = (diry < 0) ? (my - ssmidy(p)) : (ssmidy(p) - my);
                dx = ssmidx(p) - mx;
                if ((SX0(p) <= mx) && (SX1(p) >= mx) && ((dx < -6 * p->scale) || (dx > 6 * p->scale))) {
                    dx = 6 * p->scale ;
                }
                if ((dx > -6 * p->scale) && (dx < 6 * p->scale) && (dy > 0) && (dy < mind)) {
                    mind = dy;
                    oi = i;
                }
            }
        }
        if (oi == oi2) {
            for (uiobj_id_t i = UIOBJI_1; i < uiobj_table_num; ++i) {
                if (i == oi2) {
                    if (i != (uiobj_table_num - 1)) {
                        ++i;
                    } else {
                        break;
                    }
                }
                p = &uiobj_tbl[i];
                if (uiobj_kbd_dir_obj_ok(p)) {
                    dy = (diry < 0) ? (my - ssmidy(p)) : (ssmidy(p) - my);
                    dx = ssmidx(p) - mx;
                    if ((SX0(p) <= mx) && (SX1(p) >= mx) && ((dx < -6 * p->scale) || (dx > 6 * p->scale))) {
                        dx = 6 * p->scale;
                    }
                    if (dx < 0) {
                        dx = -dx;
                    }
                    if (dy < 0) {
                        dx = UIOBJ_OFFSCREEN;
                    }
                    if (dy == 0) {
                        dy = 1;
                    }
                    slope = (dx * 100) / dy;
                    if ((slope >= 0) && (slope < 0x2c)) {
                        dist = (dx * dx) + (dy * dy);
                        if (dist < mind) {
                            mind = dist;
                            oi = i;
                        }
                    }
                }
            }
        }
    }
    if ((dirx != 0) && (diry == 0)) {
        for (uiobj_id_t i = UIOBJI_1; i < uiobj_table_num; ++i) {
            if (i == oi2) {
                if (i != (uiobj_table_num - 1)) {
                    ++i;
                } else {
                    break;
                }
            }
            p = &uiobj_tbl[i];
            if (uiobj_kbd_dir_obj_ok(p)) {
                dx = (dirx < 0) ? (mx - ssmidx(p)) : (ssmidx(p) - mx);
                dy = ssmidy(p) - my;
                if ((SY0(p) <= my) && (SY1(p) >= my) && ((dy < -6 * p->scale) || (dy > 6 * p->scale))) {
                    dy = 6 * p->scale;
                }
                if ((dy > -6 * p->scale) && (dy < 6 * p->scale) && (dx > 0) && (dx < mind)) {
                    mind = dx;
                    oi = i;
                }
            }
        }
        if (oi == oi2) {
            for (uiobj_id_t i = UIOBJI_1; i < uiobj_table_num; ++i) {
                if (i == oi2) {
                    if (i != (uiobj_table_num - 1)) {
                        ++i;
                    } else {
                        break;
                    }
                }
                p = &uiobj_tbl[i];
                if (uiobj_kbd_dir_obj_ok(p)) {
                    dx = (dirx < 0) ? (mx - ssmidx(p)) : (ssmidx(p) - mx);
                    dy = ssmidy(p) - my;
                    if ((SY0(p) <= my) && (SY1(p) >= my) && ((dy < -6 * p->scale) || (dy > 6 * p->scale))) {
                        dy = 6 * p->scale;
                    }
                    if (dy < 0) {
                        dy = -dy;
                    }
                    if (dx < 0) {
                        dy = UIOBJ_OFFSCREEN;
                    }
                    if (dx == 0) {
                        dx = 1;
                    }
                    slope = (dy * 100) / dx;
                    if ((slope >= 0) && (slope < 0x2c)) {
                        dist = (dx * dx) + (dy * dy);
                        if (dist < mind) {
                            mind = dist;
                            oi = i;
                        }
                    }
                }
            }
        }
    }
    if ((dirx != 0) && (diry != 0)) {
        for (uiobj_id_t i = UIOBJI_1; i < uiobj_table_num; ++i) {
            if (i == oi2) {
                if (i != (uiobj_table_num - 1)) {
                    ++i;
                } else {
                    break;
                }
            }
            p = &uiobj_tbl[i];
            if (uiobj_kbd_dir_obj_ok(p)) {
                dx = (dirx < 0) ? (mx - ssmidx(p)) : (ssmidx(p) - mx);
                dy = (diry < 0) ? (my - ssmidy(p)) : (ssmidy(p) - my);
                if ((dx < 0) || (dy < 0)) {
                    slope = UIOBJ_OFFSCREEN;
                    continue;
                }
                if ((dx >= dy) && (dy != 0)) {
                    slope = (dy * 100) / dx;
                }
                if ((dy > dx) && (dx != 0)) {
                    slope = (dx * 100) / dy;
                }
                if ((dx == 0) || (dy == 0)) {
                    slope = UIOBJ_OFFSCREEN;
                }
                if ((slope >= 34) && (slope <= 105)) {
                    dist = (dx * dx) + (dy * dy);
                    if (dist < mind) {
                        mind = dist;
                        oi = i;
                    }
                }
            }
        }
    }
    return oi;
}

static uiobj_id_t uiobj_kbd_dir_key(int dirx, int diry)
{
    if (uiobj_flag_select_list_active && (diry != 0)) {
        return uiobj_kbd_dir_key_dy_list(diry);
    } else {
        int mx, my;
        uiobj_id_t oi, oi2;
        if (1/*mouse_initialized*/) {
            mx = mouse_get_x();
            my = mouse_get_y();
        }  else {
            mx = mouse_stored_x;
            my = mouse_stored_y;
        }
        oi2 = UIOBJI_NONE;
        oi = uiobj_table_num - 1;
        while (oi > UIOBJI_NONE) {
            uiobj_t *p = &uiobj_tbl[oi];
            if (p->type < UIOBJ_TYPE_SCROLLAREA) {
                if (uiobj_is_at_xy(p, mx, my)) {
                    if (p->type == UIOBJ_TYPE_TEXTLINE) {
                        if (p->ta.z12) {
                            oi2 = oi;
                        }
                    } else {
                        oi2 = oi;
                    }
                }
            }
            --oi;
        }
        /*15a7a*/
        oi = oi2;
        if ((dirx == 0) && (diry == 0)) {
            return oi;
        }
        oi = uiobj_kbd_dir_key_dxdy(dirx, diry, oi2, mx, my);
        if ((oi != oi2) && (oi != UIOBJI_NONE)) {
            uiobj_t *p = &uiobj_tbl[oi];
            mouse_stored_x = ssmidx(p);
            mouse_stored_y = ssmidy(p);
            if (mouse_onscreen_xy(mouse_stored_x, mouse_stored_y)) {
                ui_cursor_update_gfx_i(mouse_stored_x, mouse_stored_y);
                uiobj_mouseoff = ui_cursor_mouseoff;
                mouse_stored_x -= uiobj_mouseoff;
                mouse_stored_y -= uiobj_mouseoff;
                mouse_set_xy(mouse_stored_x, mouse_stored_y);
/*
                ui_cursor_erase_front();
                ui_cursor_store_bg_front(mouse_stored_x, mouse_stored_y);
                ui_cursor_draw_front(mouse_stored_x, mouse_stored_y);
*/
                /*hw_video_redraw_front();*/
            }
        }
        return oi;
    }
}

static uiobj_id_t uiobj_handle_kbd_find_alt(uiobj_id_t oi, uint32_t key)
{
    const uiobj_t *p = &uiobj_tbl[oi];
    while (1
      && (oi != uiobj_table_num)
      && ((KBD_GET_KEYMOD(key) != p->key) || (p->type == UIOBJ_TYPE_ALTSTR))
      && ((p->type != UIOBJ_TYPE_ALTSTR) || !KBD_MOD_ONLY_ALT(key) || (KBD_GET_KEY(key) != p->key))
    ) {
        ++oi;
        p = &uiobj_tbl[oi];
    }
    return oi;
}

static uint32_t uiobj_handle_kbd(uiobj_id_t *oiptr)
{
    uint32_t key = kbd_get_keypress();
    uiobj_id_t /*si*/oi, /*di*/oi2;
    bool flag_reset_alt_str;
    if (uiobj_kbd_alt_oi >= uiobj_table_num) {
        uiobj_kbd_alt_oi = UIOBJI_NONE;
    }
    oi = uiobj_kbd_alt_oi + 1;
    if ((KBD_GET_KEY(key) >= MOO_KEY_a) && (KBD_GET_KEY(key) <= MOO_KEY_z)) {
        key -= MOO_KEY_a - MOO_KEY_A;
    }
    oi = uiobj_handle_kbd_find_alt(oi, key);
    if (oi == uiobj_table_num) {
        oi = uiobj_handle_kbd_find_alt(1, key);
    }
    uiobj_kbd_alt_oi = oi;
    flag_reset_alt_str = true;
    if (oi < uiobj_table_num) {
        uiobj_t *p = &uiobj_tbl[oi];
        *oiptr = oi;
        if (mouse_onscreen_xy(SX0(p), SY0(p))) {
            mouse_stored_x = ssmidx(p);
            mouse_stored_y = ssmidy(p);
            if (mouse_onscreen_xy(mouse_stored_x, mouse_stored_y)) {
                ui_cursor_update_gfx_i(mouse_stored_x, mouse_stored_y);
                uiobj_mouseoff = ui_cursor_mouseoff;
                mouse_stored_x -= uiobj_mouseoff;
                mouse_stored_y -= uiobj_mouseoff;
                mouse_set_xy(mouse_stored_x, mouse_stored_y);
/*
                ui_cursor_erase_front();
                ui_cursor_store_bg_front(mouse_stored_x, mouse_stored_y);
                ui_cursor_draw_front(mouse_stored_x, mouse_stored_y);
*/
                /*hw_video_redraw_front();*/
            }
        }
        if (p->type == UIOBJ_TYPE_ALTSTR) {
            if (++p->t8.pos >= p->t8.len) {
                p->t8.pos = 0;
            } else {
                *oiptr = 0;
                key = MOO_KEY_UNKNOWN;
            }
            p->key = p->t8.str[p->t8.pos];
            flag_reset_alt_str = false;
        }
    } else {
        int dirx, diry;
        dirx = 0;
        diry = 0;
        oi2 = *oiptr;
        switch (KBD_GET_KEYMOD(key)) {
            case MOO_KEY_LEFT:
            case MOO_KEY_KP4:
                dirx = -1;
                break;
            case MOO_KEY_RIGHT:
            case MOO_KEY_KP6:
                dirx = 1;
                break;
            case MOO_KEY_UP:
            case MOO_KEY_KP8:
                diry = -1;
                break;
            case MOO_KEY_DOWN:
            case MOO_KEY_KP2:
                diry = 1;
                break;
            case MOO_KEY_KP7:
                dirx = -1;
                diry = -1;
                break;
            case MOO_KEY_KP9:
                dirx = 1;
                diry = -1;
                break;
            case MOO_KEY_KP1:
                dirx = -1;
                diry = 1;
                break;
            case MOO_KEY_KP3:
                dirx = 1;
                diry = 1;
                break;
            default:
                break;
        }
        if ((dirx || diry) && (KBD_GET_MOD(key) == 0)) {
            oi2 = uiobj_kbd_dir_key(dirx, diry);
        }
        *oiptr = oi2;
    }
    if (flag_reset_alt_str) {
        for (uiobj_id_t oi3 = UIOBJI_NONE; oi3 < uiobj_table_num; ++oi3) {
            uiobj_t *p = &uiobj_tbl[oi3];
            if (p->type == UIOBJ_TYPE_ALTSTR) {
                p->t8.pos = 0;
                p->key = p->t8.str[0];
            }
        }
    }
    return key;
}

static void uiobj_click_obj(uiobj_id_t oi, int mx, int my)
{
    if (mouse_offscreen_xy(mx, my)) {
        return;
    }
    if (1/*mouse_flag_initialized*/) {
        uiobj_t *p = &uiobj_tbl[oi];
        if (uiobj_focus_oi != oi) {
            ui_cursor_erase_front();
            if (uiobj_focus_oi != UIOBJI_ESC) {
                uiobj_t *q = &uiobj_tbl[uiobj_focus_oi];
                /*if (uiobj_focus_oi != oi) {  redundant, checked above */
                if ((q->type != UIOBJ_TYPE_SETVAL) || (p->type == UIOBJ_TYPE_SETVAL)) {
                    if (q->type == UIOBJ_TYPE_TEXTLINE) {
                        if ((p->type == UIOBJ_TYPE_TEXTLINE) && p->ta.z12) {
                            uiobj_handle_click(uiobj_focus_oi, false);
                        }
                    } else {
                        uiobj_handle_click(uiobj_focus_oi, false);
                    }
                }
            }
            uiobj_focus_oi = oi;
            uiobj_handle_click(oi, true);
            if (p->type == UIOBJ_TYPE_TEXTINPUT) {
                mx = mouse_get_x();
                my = mouse_get_y();
            }
            ui_cursor_store_bg_front(mx, my);
            ui_cursor_draw_front(mx, my);
            mouse_set_xy(mx, my);
        }
    } else {
        /*don't care*/
    }
}

static inline void uiobj_finish_callback_delay_p(int delay)
{
    if (uiobj_flag_have_cb) {
        ui_delay_prepare();
        /* vgabuf_select_back() */
        uiobj_do_callback();
        ui_palette_set_n();
        uiobj_finish_frame();
        ui_delay_ticks_or_click(delay);
    } else {
        ui_palette_set_n();
        uiobj_finish_frame();
    }
}

static void uiobj_finish_callback_delay_1(void)
{
    uiobj_finish_callback_delay_p(1);
}

static void uiobj_finish_callback_delay_stored(void)
{
    uiobj_finish_callback_delay_p(uiobj_delay);
}

static void uiobj_slider_plus(uiobj_t *p)
{
    uint16_t vmin = p->t6.vmin;
    uint16_t value = *p->vptr;
    uint16_t vdiff = p->t6.vmax - vmin;
    int newval = ((value - vmin) * 100) / vdiff + 5;
    if (newval <= 100) {
        newval = (newval * vdiff) / 100 + vmin;
    } else {
        newval = p->t6.vmax;
    }
    value = newval;
    if (p->t6.fmax < value) {
        value = p->t6.fmax;
    }
    *p->vptr = value;
}

static void uiobj_slider_minus(uiobj_t *p)
{
    uint16_t vmin = p->t6.vmin;
    uint16_t value = *p->vptr;
    uint16_t vdiff = p->t6.vmax - vmin;
    int newval = ((value - vmin) * 100) / vdiff - 5;
    if (newval >= 0) {
        newval = (newval * vdiff) / 100 + vmin;
    } else {
        newval = p->t6.vmin;
    }
    value = newval;
    if (p->t6.fmin > value) {
        value = p->t6.fmin;
    }
    *p->vptr = value;
}

static uiobj_id_t uiobj_handle_input_sub0(void)
{
    uiobj_id_t oi = UIOBJI_NONE;
    uiobj_t *p;
    int mx = mouse_get_x(), my = mouse_get_y(), mb;
    uiobj_focus_oi = UIOBJI_ESC;
    uiobj_clicked_oi = UIOBJI_NONE;
    uiobj_mouseoff = ui_cursor_mouseoff;
    if (kbd_have_keypress()) {
        uint32_t key = uiobj_handle_kbd(&oi);
        if (KBD_GET_KEY(key) == MOO_KEY_UNKNOWN) {
            return UIOBJI_NONE;
        }
        /* checks for F11 and F12 debug keys omitted */
        if (KBD_GET_KEY(key) == MOO_KEY_F1) {
            if (uiobj_help_id != -1) {
                int id;
                id = uiobj_help_id;
                oi = uiobj_at_cursor();
                if ((oi != UIOBJI_NONE) && (uiobj_tbl[oi].helpid != -1)) {
                    id = uiobj_tbl[oi].helpid;
                }
                ui_help(id);
            }
            return UIOBJI_NONE;
        }
        if (KBD_GET_KEYMOD(key) == MOO_KEY_ESCAPE) {
            return UIOBJI_ESC;
        }
        p = &uiobj_tbl[oi];
        if (p->type == UIOBJ_TYPE_ALTSTR) {
            return oi;
        }
        if (KBD_GET_KEYMOD(key) == p->key) {
            if (p->type == UIOBJ_TYPE_SLIDER) {
                return UIOBJI_NONE;
            }
            if (oi != UIOBJI_NONE) {
                mx = ssmidx(p);
                my = ssmidy(p);
                uiobj_click_obj(oi, mx, my);
                if (p->type == UIOBJ_TYPE_TOGGLE) {
                    if (*p->vptr == 0) {
                        *p->vptr = 1;
                    } else {
                        *p->vptr = 0;
                    }
                } else if (p->type == UIOBJ_TYPE_SET) {
                    if (*p->vptr == 0) {
                        *p->vptr = 1;
                    }
                } else if (p->type == UIOBJ_TYPE_T9) {
                    uiobj_focus_oi = UIOBJI_ESC;
                    return p->t9.uiobji;
                }
            }
            uiobj_finish_callback_delay_1();
            uiobj_focus_oi = UIOBJI_ESC;
            return oi;
        }
        if (KBD_GET_KEY(key) == MOO_KEY_RETURN) {
            oi = uiobj_find_obj_at_cursor();
            if (oi != UIOBJI_NONE) {
                p = &uiobj_tbl[oi];
                if (p->type != UIOBJ_TYPE_SLIDER) {
                    uiobj_click_obj(oi, mx, my);
                }
                if (p->type == UIOBJ_TYPE_TOGGLE) {
                    if (*p->vptr == 0) {
                        *p->vptr = 1;
                    } else {
                        *p->vptr = 0;
                    }
                } else if (p->type == UIOBJ_TYPE_SET) {
                    if (*p->vptr == 0) {
                        *p->vptr = 1;
                    }
                } else if (p->type == UIOBJ_TYPE_T9) {
                    uiobj_focus_oi = UIOBJI_ESC;
                    return p->t9.uiobji;
                }
                if (uiobj_flag_skip_delay == 0) {
                    uiobj_finish_callback_delay_1();
                }
                uiobj_focus_oi = UIOBJI_ESC;
                return oi;
            } else {
                if (uiobj_flag_select_list_active) {
                    for (oi = UIOBJI_1; oi < uiobj_table_num; ++oi) {
                        p = &uiobj_tbl[oi];
                        if ((p->type == UIOBJ_TYPE_TEXTLINE) && (*p->vptr == p->ta.z18) && p->ta.z12) {
                            uiobj_focus_oi = UIOBJI_ESC;
                            return oi;
                        }
                    }
                }
            }
        }
        if ((KBD_GET_KEY(key) == MOO_KEY_PLUS) || (KBD_GET_KEY(key) == MOO_KEY_MINUS)) {
            oi = uiobj_find_obj_at_cursor();
            if (oi != UIOBJI_NONE) {
                p = &uiobj_tbl[oi];
                if (p->type == UIOBJ_TYPE_SLIDER) {
                    if (KBD_GET_KEY(key) == MOO_KEY_PLUS) {
                        uiobj_slider_plus(p);
                    } else {
                        uiobj_slider_minus(p);
                    }
                    uiobj_focus_oi = UIOBJI_ESC;
                    return oi;
                } else {
                    uiobj_focus_oi = UIOBJI_ESC;
                    return UIOBJI_NONE;
                }
            }
        }
        uiobj_focus_oi = UIOBJI_ESC;
        return UIOBJI_NONE;
    }
    if (mouse_buttons == 0) {
        if (!mouse_getclear_click_hw()) {
            return UIOBJI_NONE;
        }
        mb = mouse_click_buttons;
        if (mb == MOUSE_BUTTON_MASK_RIGHT) {
            mouse_getclear_click_hw();
            mouse_getclear_click_sw();
            return UIOBJI_ESC;
        } else {
            mx = mouse_get_click_x();
            my = mouse_get_click_y();
            oi = UIOBJI_NONE;
            /*key = 0;*/
            ui_cursor_update_gfx_i(mx, my);
            uiobj_mouseoff = ui_cursor_mouseoff;
            for (uiobj_id_t oi2 = UIOBJI_NONE; oi2 < uiobj_table_num; ++oi2) {
                p = &uiobj_tbl[oi2];
                if (!uiobj_is_at_xy(p, mx, my)) {
                    continue;
                }
                oi = oi2;
                break;
            }
            p = &uiobj_tbl[oi];
            if (oi != UIOBJI_NONE) {
                uiobj_clicked_oi = oi;
                uiobj_click_obj(oi, mx, my);
                uiobj_finish_callback_delay_1();
            }
            uiobj_focus_oi = UIOBJI_ESC;
            if (oi != UIOBJI_NONE) {
                mouse_getclear_click_sw();
            }
            if (p->type == UIOBJ_TYPE_T9) {
                p = &uiobj_tbl[oi];
                return p->t9.uiobji;
            } else {
                uiobj_clicked_oi = oi;
                if (mb == MOUSE_BUTTON_MASK_RIGHT) {
                    return -oi;
                } else {
                    return oi;
                }
            }
        }
    } else {
        mb = mouse_buttons;
        if (mb == MOUSE_BUTTON_MASK_RIGHT) {
            while ((mb = mouse_buttons) == MOUSE_BUTTON_MASK_RIGHT) {
                uiobj_finish_callback_delay_1();
            }
            mouse_getclear_click_hw();
            mouse_getclear_click_sw();
            return UIOBJI_ESC;
        }
        while (mouse_buttons != 0) {
            mx = mouse_get_x();
            my = mouse_get_y();
            uiobj_mouseoff = ui_cursor_mouseoff;
            oi = uiobj_find_obj_at_cursor();
            if (oi == UIOBJI_NONE) {
                if (uiobj_focus_oi != UIOBJI_ESC) {
                    p = &uiobj_tbl[uiobj_focus_oi];
                    if (p->type == UIOBJ_TYPE_SLIDER) {
                        uiobj_do_callback();
                    }
                    if ((p->type != UIOBJ_TYPE_SETVAL) && (p->type != UIOBJ_TYPE_TEXTLINE)) {
                        ui_cursor_erase_front();
                        uiobj_handle_click(uiobj_focus_oi, false);
                        ui_cursor_store_bg_front(mx, my);
                        ui_cursor_draw_front(mx, my);
                        mouse_set_xy(mx, my);
                    }
                    uiobj_focus_oi = UIOBJI_ESC;
                }
                mouse_set_click_xy(mx, my);
                break;
            }
            p = &uiobj_tbl[oi];
            if ((oi != uiobj_focus_oi) && (p->type != UIOBJ_TYPE_TEXTINPUT)) {
                /* WASBUG? MOO1 does not check for uiobj_tbl[-1] */
                if ((uiobj_focus_oi >= 0) && (uiobj_tbl[uiobj_focus_oi].type == UIOBJ_TYPE_SLIDER)) {
                    uiobj_do_callback();
                }
                uiobj_click_obj(oi, mx, my);
            }
            uiobj_clicked_oi = oi;
            if (uiobj_flag_skip_delay != 0) {
                break;
            }
            if (mouse_buttons != 0) {
                uiobj_finish_callback_delay_stored();
            }
        }
        if (uiobj_tbl[uiobj_clicked_oi].type == UIOBJ_TYPE_SLIDER) {
            uiobj_do_callback();
        }
        uiobj_clicked_oi = UIOBJI_NONE;
        if (oi != UIOBJI_NONE) {
            mouse_getclear_click_hw();
            mouse_getclear_click_sw();
            switch (p->type) {
                case UIOBJ_TYPE_SET:
                    if (*p->vptr == 0) {
                        *p->vptr = 1;
                    }
                    break;
                case UIOBJ_TYPE_T9:
                    if (mb != MOUSE_BUTTON_MASK_RIGHT) {
                        uiobj_focus_oi = UIOBJI_ESC;
                        p = &uiobj_tbl[oi];
                        return p->t9.uiobji;
                    }
                    return UIOBJI_ESC;
                case UIOBJ_TYPE_TOGGLE:
                    if (*p->vptr == 0) {
                        *p->vptr = 1;
                    } else {
                        *p->vptr = 0;
                    }
                    break;
                case UIOBJ_TYPE_TEXTINPUT:
                    uiobj_click_obj(oi, mx, my);
                default:
                    break;
            }
        }
        uiobj_focus_oi = UIOBJI_ESC;
        if (mb == MOUSE_BUTTON_MASK_RIGHT) {
            return -oi;
        } else {
            return oi;
        }
    }

    return UIOBJI_NONE;
}

static void uiobj_add_t03_do(uint16_t x, uint16_t y, const char *str, uint8_t *lbxdata, mookey_t key, int16_t helpid)
{
    uiobj_t *p = &uiobj_tbl[uiobj_table_num];
    p->scale = vgabuf_scale;
    p->x0 = x;
    p->y0 = y;
    p->x1 = x + lbxgfx_get_w(lbxdata) - 1;
    p->y1 = y + lbxgfx_get_h(lbxdata) - 1;
    p->t0.str = str;
    p->t0.fontnum = lbxfont_get_current_fontnum();
    p->t0.fonta2 = lbxfont_get_current_fonta2();
    p->helpid = helpid;
    p->t0.lbxdata = lbxdata;
    p->t0.indep = lbxgfx_get_indep(lbxdata);
    if ((KBD_GET_KEY(key) >= MOO_KEY_a) && (KBD_GET_KEY(key) <= MOO_KEY_z)) {
        key -= MOO_KEY_a - MOO_KEY_A;
    }
    p->key = key;
}

/* -------------------------------------------------------------------------- */

void uiobj_table_clear(void)
{
    uiobj_table_num = 1;
    uiobj_focus_oi = UIOBJI_ESC;
    uiobj_clicked_oi = UIOBJI_NONE;
}

void uiobj_table_set_last(uiobj_id_t oi)
{
    uiobj_table_num = oi + 1;
    uiobj_focus_oi = UIOBJI_ESC;
}

void uiobj_table_num_store(void)
{
    uiobj_table_num_old = uiobj_table_num;
    uiobj_table_num = 0;
    uiobj_flag_have_cb = false;
}

void uiobj_table_num_restore(void)
{
    uiobj_table_num = uiobj_table_num_old;
    if (uiobj_callback) {
        uiobj_flag_have_cb = true;
    }
}

void uiobj_handle_objects(void)
{
    for (uiobj_id_t i = UIOBJI_1; i < uiobj_table_num; ++i) {
        uiobj_t *p = &uiobj_tbl[i];
        if ((i == uiobj_focus_oi) && (p->type != UIOBJ_TYPE_TEXTINPUT)) {
            uiobj_handle_click(i, true);
        } else {
            uiobj_handle_objects_sub1(i);
        }
    }
}

uiobj_id_t uiobj_handle_input_cond(void)
{
    if (uiobj_handle_downcount > 0) {
        --uiobj_handle_downcount;
        return UIOBJI_NONE;
    }
    uiobj_handle_downcount = 0;
    if (uiobj_table_num <= 1) {
        return UIOBJI_NONE;
    }
    if (1/*mouse_initialized*/) {
        return uiobj_handle_input_sub0();
    } else {
        return UIOBJI_NONE;/*uiobj_handle_input_sub1();*/
    }
}

void uiobj_finish_frame(void)
{
    int mx, my;
    hw_event_handle();
    mx = mouse_get_x();
    my = mouse_get_y();
    uiobj_handle_objects();
    ui_cursor_update_gfx_i(mx, my);
    ui_cursor_store_bg_back(mx, my);
    ui_cursor_draw_back(mx, my);
    vgabuf_flip();
#if 1
    /* FIXME HACK just erase it right after draw... */
    ui_cursor_copy_bg_back_to_bg_front();
    ui_cursor_erase_front();
#else
    ui_cursor_erase_front();
    ui_cursor_copy_bg_back_to_bg_front();
#endif
}

void uiobj_set_downcount(int16_t v)
{
    uiobj_handle_downcount = v;
    mouse_getclear_click_hw();
    mouse_getclear_click_sw();
}

void uiobj_set_xyoff(int xoff, int yoff)
{
    uiobj_xoff = xoff;
    uiobj_yoff = yoff;
}

void uiobj_set_help_id(int16_t v)
{
    uiobj_help_id = v;
}

void uiobj_set_hmm8_0(void)
{
    uiobj_hmm8 = 0;
}

uiobj_id_t uiobj_get_clicked_oi(void)
{
    return uiobj_clicked_oi;
}

void uiobj_set_skip_delay(bool v)
{
    uiobj_flag_skip_delay = v;
}

void uiobj_set_callback_and_delay(void (*cb)(void *), void *data, uint16_t delay)
{
    uiobj_callback = cb;
    uiobj_cbdata = data;
    uiobj_flag_have_cb = true;
    uiobj_delay = ((delay > 0) && (delay < 10)) ? delay : 2;
}

void uiobj_unset_callback(void)
{
    uiobj_callback = NULL;
    uiobj_cbdata = NULL;
    uiobj_flag_have_cb = false;
}

void uiobj_do_callback(void)
{
    if (uiobj_flag_have_cb) {
        uiobj_callback(uiobj_cbdata);
    }
}

void uiobj_set_focus(uiobj_id_t uiobji)
{
    uiobj_t *p = &uiobj_tbl[uiobji];
    int x, y;
    x = ssmidx(p);
    y = ssmidy(p);
    if (mouse_offscreen_xy(x, y)) {
        return;
    }
    ui_cursor_update_gfx_i(x, y);
    uiobj_mouseoff = ui_cursor_mouseoff;
    x -= uiobj_mouseoff;
    y -= uiobj_mouseoff;
    mouse_set_xy(x, y);
    ui_cursor_erase_front();
    ui_cursor_store_bg_front(x, y);
    ui_cursor_draw_front(x, y);
    /* needed anywhere? */
    mouse_stored_x = x;
    mouse_stored_y = y;
}

uiobj_id_t uiobj_find_obj_at_cursor(void)
{
    int x = mouse_get_x(), y = mouse_get_y();
    ui_cursor_update_gfx_i(x, y);
    uiobj_mouseoff = ui_cursor_mouseoff;
    for (uiobj_id_t i = UIOBJI_1; i < uiobj_table_num; ++i) {
        uiobj_t *p = &uiobj_tbl[i];
        if (!uiobj_is_at_xy(p, x, y)) {
            continue;
        }
        return i;
    }
    return UIOBJI_NONE;
}

uiobj_id_t uiobj_at_cursor(void)
{
    uiobj_t *p;
    uiobj_id_t i;
    int x = mouse_get_x(), y = mouse_get_y();
    ui_cursor_update_gfx_i(x, y);
    uiobj_mouseoff = ui_cursor_mouseoff;
    i = uiobj_find_obj_at_cursor();
    p = &uiobj_tbl[i];
    if (p->type == UIOBJ_TYPE_T9) {
        *p->vptr = p->t9.z18;
        i = p->t9.uiobji;
    } else if ((p->type == UIOBJ_TYPE_TEXTLINE) && !p->ta.z12) {
        i = UIOBJI_NONE;
    }
    return i;
}

uiobj_id_t uiobj_add_t0(uint16_t x, uint16_t y, const char *str, uint8_t *lbxdata, mookey_t key, int16_t helpid)
{
    uiobj_t *p = &uiobj_tbl[uiobj_table_num];
    uiobj_add_t03_do(x, y, str, lbxdata, key, helpid);
    p->type = UIOBJ_TYPE_BUTTON;
    p->vptr = 0;
    return UIOBJI_ALLOC();
}

uiobj_id_t uiobj_add_t1(uint16_t x, uint16_t y, const char *str, uint8_t *lbxdata, int16_t *vptr, mookey_t key, int16_t helpid)
{
    uiobj_t *p = &uiobj_tbl[uiobj_table_num];
    uiobj_add_t03_do(x, y, str, lbxdata, key, helpid);
    p->type = UIOBJ_TYPE_TOGGLE;
    p->vptr = vptr;
    return UIOBJI_ALLOC();
}

uiobj_id_t uiobj_add_t2(uint16_t x, uint16_t y, const char *str, uint8_t *lbxdata, int16_t *vptr, mookey_t key, int16_t helpid)
{
    uiobj_t *p = &uiobj_tbl[uiobj_table_num];
    uiobj_add_t03_do(x, y, str, lbxdata, key, helpid);
    p->type = UIOBJ_TYPE_SET;
    p->vptr = vptr;
    return UIOBJI_ALLOC();
}

uiobj_id_t uiobj_add_t3(uint16_t x, uint16_t y, const char *str, uint8_t *lbxdata, int16_t *vptr, int16_t z18, mookey_t key, int16_t helpid)
{
    uiobj_t *p = &uiobj_tbl[uiobj_table_num];
    uiobj_add_t03_do(x, y, str, lbxdata, key, helpid);
    p->type = UIOBJ_TYPE_SETVAL;
    p->vptr = vptr;
    p->t0.z18 = z18;
    return UIOBJI_ALLOC();
}

uiobj_id_t uiobj_add_textinput(int x, int y, int w, char *buf, uint16_t max_chars, uint8_t rcolor, bool alignr, uint16_t z1e, const uint8_t *colortbl, mookey_t key, int16_t helpid)
{
    uiobj_t *p = &uiobj_tbl[uiobj_table_num];
    p->scale = vgabuf_scale;
    p->x0 = x;
    p->y0 = y;
    p->x1 = x + w;
    p->y1 = y + lbxfont_get_height();
    p->t4.fontnum = lbxfont_get_current_fontnum();
    p->t4.fonta2 = lbxfont_get_current_fonta2();
    p->t4.fonta4 = lbxfont_get_current_fonta2b();
    p->t4.max_chars = max_chars;
    p->t4.buf = buf;
    p->t4.rectcolor = rcolor;
    p->t4.align_right = alignr;
    p->t4.z1e = z1e;
    p->t4.colortbl = colortbl;
    p->type = UIOBJ_TYPE_TEXTINPUT;
    p->helpid = helpid;
    p->vptr = 0;
    if ((KBD_GET_KEY(key) >= MOO_KEY_a) && (KBD_GET_KEY(key) <= MOO_KEY_z)) {
        key -= MOO_KEY_a - MOO_KEY_A;
    }
    p->key = key;
    return UIOBJI_ALLOC();
}

uiobj_id_t uiobj_add_slider(uint16_t x0, uint16_t y0, uint16_t vmin, uint16_t vmax, uint16_t fmin, uint16_t fmax, uint16_t w, uint16_t h, int16_t *vptr, mookey_t key, int16_t helpid)
{
    uiobj_t *p = &uiobj_tbl[uiobj_table_num];
    p->scale = vgabuf_scale;
    p->x0 = x0;
    p->y0 = y0;
    p->x1 = x0 + w;
    p->y1 = y0 + h;
    p->t6.vmin = vmin;
    p->t6.vmax = vmax;
    p->t6.fmin = fmin;
    p->t6.fmax = fmax;
    p->t6.vertical = (h > w);
    p->type = UIOBJ_TYPE_SLIDER;
    p->helpid = helpid;
    p->vptr = vptr;
    if ((KBD_GET_KEY(key) >= MOO_KEY_a) && (KBD_GET_KEY(key) <= MOO_KEY_z)) {
        key -= MOO_KEY_a - MOO_KEY_A;
    }
    p->key = key;
    return UIOBJI_ALLOC();
}

uiobj_id_t uiobj_add_mousearea(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, mookey_t key, int16_t helpid)
{
    uiobj_t *p = &uiobj_tbl[uiobj_table_num];
    p->scale = vgabuf_scale;
    p->x0 = x0;
    p->y0 = y0;
    p->x1 = x1;
    p->y1 = y1;
    p->type = UIOBJ_TYPE_MOUSEAREA;
    p->helpid = helpid;
    p->vptr = 0;
    if ((KBD_GET_KEY(key) >= MOO_KEY_a) && (KBD_GET_KEY(key) <= MOO_KEY_z)) {
        key -= MOO_KEY_a - MOO_KEY_A;
    }
    p->key = key;
    return UIOBJI_ALLOC();
}

uiobj_id_t uiobj_add_mousearea_limited(int16_t x0, int16_t y0, int16_t x1, int16_t y1, mookey_t key, int16_t helpid)
{
    uiobj_t *p = &uiobj_tbl[uiobj_table_num];
    if (vgabuf_limits_outside(x0, y0, x1, y1)) {
        return UIOBJI_OUTSIDE;
    }
    vgabuf_limits_clamp_rect(&x0, &y0, &x1, &y1);
    p->scale = 1;
    p->x0 = x0;
    p->y0 = y0;
    p->x1 = x1;
    p->y1 = y1;
    p->type = UIOBJ_TYPE_MOUSEAREA;
    p->helpid = helpid;
    p->vptr = 0;
    p->key = key;
    return UIOBJI_ALLOC();
}

uiobj_id_t uiobj_add_mousearea_all(mookey_t key, int16_t helpid)
{
    return uiobj_add_mousearea(VGABUF_RECT, key, helpid);
}

uiobj_id_t uiobj_add_inputkey(uint32_t key)
{
    uiobj_t *p = &uiobj_tbl[uiobj_table_num];
    p->scale = 1;
    p->x0 = UIOBJ_OFFSCREEN;
    p->y0 = UIOBJ_OFFSCREEN;
    p->x1 = UIOBJ_OFFSCREEN;
    p->y1 = UIOBJ_OFFSCREEN;
    p->type = UIOBJ_TYPE_MOUSEAREA;
    p->helpid = -1;
    p->vptr = 0;
    if ((KBD_GET_KEY(key) >= MOO_KEY_a) && (KBD_GET_KEY(key) <= MOO_KEY_z)) {
        key -= MOO_KEY_a - MOO_KEY_A;
    }
    p->key = key;
    return UIOBJI_ALLOC();
}

uiobj_id_t uiobj_add_alt_str(const char *str)
{
    uiobj_t *p = &uiobj_tbl[uiobj_table_num];
    int len = 0;
    while ((str[len] != 0) && (len < 0x1e)) {
        ++len;
    }
    p->scale = 1;
    p->x0 = UIOBJ_OFFSCREEN;
    p->y0 = UIOBJ_OFFSCREEN;
    p->x1 = UIOBJ_OFFSCREEN;
    p->y1 = UIOBJ_OFFSCREEN;
    p->type = UIOBJ_TYPE_ALTSTR;
    p->helpid = -1;
    p->vptr = 0;
    p->t8.str = str;
    p->t8.pos = 0;
    p->t8.len = len;
    {
        char b = *str;
        if ((b >= 'a') && (b <= 'z')) {
            b -= 'a' - 'A';
        }
        p->key = b;
    }
    return UIOBJI_ALLOC();
}

uiobj_id_t uiobj_add_ta(uint16_t x, uint16_t y, uint16_t w, const char *str, bool z12, int16_t *vptr, int16_t z18, uint16_t subtype, uint8_t *sp0p, uint16_t sp0v, uint16_t sp1, uint16_t sp2, uint16_t sp3, mookey_t key, int16_t helpid)
{
    uiobj_t *p = &uiobj_tbl[uiobj_table_num];
    p->scale = vgabuf_scale;
    p->x0 = x;
    p->y0 = y - 1;
    p->x1 = x + w;
    p->y1 = y + lbxfont_get_height() + 1;
    p->ta.fontnum = lbxfont_get_current_fontnum();
    p->ta.fonta2 = lbxfont_get_current_fonta2();
    p->ta.fonta2b = lbxfont_get_current_fonta2b();
    p->ta.z18 = z18;
    p->ta.z12 = z12;
    p->ta.str = str;
    p->ta.subtype = subtype;
    p->ta.sp0p = sp0p;
    p->ta.sp0v = sp0v;
    p->ta.sp1 = sp1;
    p->ta.sp2 = sp2;
    p->ta.sp3 = sp3;
    p->type = UIOBJ_TYPE_TEXTLINE;
    p->helpid = helpid;
    p->vptr = vptr;
    if ((KBD_GET_KEY(key) >= MOO_KEY_a) && (KBD_GET_KEY(key) <= MOO_KEY_z)) {
        key -= MOO_KEY_a - MOO_KEY_A;
    }
    p->key = key;
    return UIOBJI_ALLOC();
}

uiobj_id_t uiobj_add_scrollarea(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t xscale, uint16_t yscale, int16_t *xptr, int16_t *yptr, int16_t helpid)
{
    uiobj_t *p = &uiobj_tbl[uiobj_table_num];
    p->scale = vgabuf_scale;
    p->x0 = x;
    p->y0 = y;
    p->x1 = x + w * xscale;
    p->y1 = y + h * yscale;
    p->tb.xdiv = w * p->scale;
    p->tb.ydiv = h * p->scale;
    p->tb.xptr = xptr;
    p->tb.yptr = yptr;
    p->type = UIOBJ_TYPE_SCROLLAREA;
    p->helpid = helpid;
    p->vptr = 0;
    p->key = MOO_KEY_UNKNOWN;
    return UIOBJI_ALLOC();
}

void uiobj_dec_y1(uiobj_id_t oi)
{
    --uiobj_tbl[oi].y1;
}

void uiobj_ta_set_val_0(uiobj_id_t oi)
{
    uiobj_t *p = &uiobj_tbl[oi];
    if (p->type == UIOBJ_TYPE_TEXTLINE) {
        *p->vptr = 0;
    }
}

void uiobj_ta_set_val_1(uiobj_id_t oi)
{
    uiobj_t *p = &uiobj_tbl[oi];
    if (p->type == UIOBJ_TYPE_TEXTLINE) {
        *p->vptr = 1;
    }
}

int16_t uiobj_select_from_list1(int x, int y, int w, const char *title, char const * const *strtbl, int16_t *selptr, const bool *condtbl, uint16_t subtype, uint8_t *sp0p, uint16_t sp0v, uint16_t sp1, uint16_t sp2, uint16_t sp3, int16_t helpid)
{
    int h, dy, ty = y, di = -1;
    bool flag_done = false, toz12, flag_copy_buf = false;
    uint16_t itemi = 0, v6 = 0;
    uiobj_id_t oi = UIOBJI_NONE, oi_title;
    int16_t v18 = 0;
    char const * const *s = strtbl;

    uiobj_flag_select_list_active = true;
    uiobj_set_downcount(1);
    uiobj_table_clear();
    h = lbxfont_get_height();
    dy = lbxfont_get_gap_h() + h;

    while (!flag_done) {
        if (*s == 0) {
            flag_done = true;
            break;
        }
        if (!v6) {
            if ((!condtbl) || condtbl[itemi]) {
                di = itemi;
                v6 = 1;
            }
        }
        /*18a50*/
        ty += dy;
        if (!condtbl) {
            toz12 = true;
        } else {
            toz12 = condtbl[itemi];
        }
        uiobj_add_ta(x, ty, w, *s, toz12, selptr, itemi, subtype, sp0p, sp0v, sp1, sp2, sp3, MOO_KEY_UNKNOWN, helpid);
        ++itemi;
        ++s;
    }

    v6 = itemi;
    lbxfont_select(lbxfont_get_current_fontnum(), lbxfont_get_current_fonta2(), lbxfont_get_current_fonta4(), 0);
    oi_title = uiobj_add_ta(x, y, w, title, false, &v18, 1, 0, 0, 0, 0, 0, 0, MOO_KEY_UNKNOWN, uiobj_help_id);

    if ((*selptr < 0) || (*selptr >= v6) || (*selptr < di)) {
        if ((di >= 0) && (di < v6)) {
            *selptr = uiobj_tbl[di + 1].ta.z18;
        } else {
            *selptr = -1;
        }
    }

    flag_done = false;
    oi = UIOBJI_NONE;

    while (!flag_done) {
        ui_delay_prepare();
        oi = uiobj_handle_input_cond();
        if (oi != UIOBJI_NONE) {
            flag_done = true;
        }
        if ((oi == oi_title) || ((oi > UIOBJI_NONE) && condtbl && !condtbl[oi - 1])) {
            flag_done = false;
        }
        if (flag_done) {
            break;
        }
        uiobj_do_callback();
        if (uiobj_hmm8 != 0) {
            int oi2;
            oi2 = uiobj_at_cursor();
            if (oi2 > 0) {
                *selptr = uiobj_tbl[oi2].ta.z18;
            }
        }
        ui_palette_set_n();
        uiobj_finish_frame();
        if (!flag_copy_buf) {
            ui_draw_copy_buf();
            flag_copy_buf = true;
        }
        ui_delay_ticks_or_click(uiobj_delay);
    }
    uiobj_table_clear();
    uiobj_flag_select_list_active = false;
    uiobj_hmm8 = 1;
    mouse_getclear_click_hw();
    mouse_getclear_click_sw();
    if (oi < 0) {
        return -1;
    }
    return oi - 1;
}

int16_t uiobj_select_from_list2(int x, int y, int w, const char *title, char const * const *strtbl, int16_t *selptr, const bool *condtbl, int linenum, int upx, int upy, uint8_t *uplbx, int dnx, int dny, uint8_t *dnlbx, uint16_t subtype, uint8_t *sp0p, uint16_t sp0v, uint16_t sp1, uint16_t sp2, uint16_t sp3, int16_t helpid)
{
    int h, dy, ty, linei = 0, itemi = 0, itemnum, itemoffs, foundi = 0;
    bool flag_done = false, flag_copy_buf = false, flag_found = false;
    uint16_t fonta4, fonta2b;
    uiobj_id_t oi = UIOBJI_NONE, oi_title, oi_up, oi_dn;
    int16_t v18 = 0, upvar, dnvar, curval;
    char const * const *s = strtbl;

    uiobj_flag_select_list_active = true;
    uiobj_flag_select_list_multipage = true;
    uiobj_kbd_movey = 0;
    fonta4 = lbxfont_get_current_fonta4();
    fonta2b = lbxfont_get_current_fonta2b();
    uiobj_set_downcount(1);
    uiobj_table_clear();
    h = lbxfont_get_height();
    dy = lbxfont_get_gap_h() + h;
    ty = y + dy;

    while (!flag_done) {
        if (*s == 0) {
            flag_done = true;
            break;
        }
        if (!flag_found) {
            if ((!condtbl) || condtbl[itemi]) {
                foundi = itemi;
                flag_found = true;
            }
        }
        ++itemi;
        ++s;
    }
    itemnum = itemi;

    {
        int i;
        i = *selptr;
        if ((i < 0) || (i >= itemnum)) {
            i = 0;
        }
        if ((i + linenum) > itemnum) {
            i = itemnum - linenum;
            SETMAX(i, 0);
        }
        itemoffs = i;
    }
    s = &strtbl[itemoffs];
    for (itemi = itemoffs; (itemi < itemnum) && (linei < linenum); ++itemi, ++linei, ++s, ty += dy) {
        uiobj_add_ta(x, ty, w, *s, (!condtbl) || condtbl[itemi], selptr, itemi, subtype, sp0p, sp0v, sp1, sp2, sp3, MOO_KEY_UNKNOWN, helpid);
    }

    if ((*selptr < 0) || (*selptr >= itemnum)) {
        if ((foundi >= 0) && (foundi < itemnum)) {
            *selptr = itemoffs;
        } else {
            *selptr = -1;
        }
    }

    lbxfont_select(lbxfont_get_current_fontnum(), lbxfont_get_current_fonta2(), fonta4, 0);
    oi_title = uiobj_add_ta(x, y, w, title, false, &v18, 1, 0, 0, 0, 0, 0, 0, MOO_KEY_UNKNOWN, uiobj_help_id);

    upvar = (itemoffs == 0) ? 1 : 0;
    dnvar = (itemi >= itemnum) ? 1 : 0;
    oi_up = uiobj_add_t2(upx, upy, "", uplbx, &upvar, MOO_KEY_PAGEUP, -1);
    oi_dn = uiobj_add_t2(dnx, dny, "", dnlbx, &dnvar, MOO_KEY_PAGEDOWN, -1);

    flag_done = false;
    curval = *selptr;

    while (!flag_done) {
        bool flag_rebuild;
        ui_delay_prepare();
        oi = uiobj_handle_input_cond();
        if ((oi < 0) || ((oi > 0) && (oi < oi_title) && uiobj_tbl[oi].ta.z12)) {
            flag_done = true;
            break;
        }
        flag_rebuild = false;
        if (oi == oi_up) {
            itemoffs -= linenum;
            SETMAX(itemoffs, 0);
            flag_rebuild = true;
        } else if (oi == oi_dn) {
            int i;
            i = itemoffs + linenum;
            if ((i + linenum) > itemnum) {
                i = itemnum - linenum;
                SETMAX(i, 0);
            }
            if (i >= itemnum) {
                i = itemoffs;
            }
            itemoffs = i;
            flag_rebuild = true;
        }
        if (uiobj_kbd_movey == 1) {
            int i, j;
            i = itemoffs + 1;
            j = itemoffs + linenum;
            while ((j < itemnum) && condtbl && (!condtbl[j])) {
                ++j;
                ++i;
            }
            if (j >= itemnum) {
                i = itemoffs;
            }
            if ((i + linenum) > itemnum) {
                i = itemnum - linenum;
                SETMAX(i, 0);
            }
            itemoffs = i;
            flag_rebuild = true;
        } else if (uiobj_kbd_movey == -1) {
            int i;
            i = itemoffs - 1;
            SETMAX(i, 0);
            while ((i >= 0) && condtbl && (!condtbl[i])) {
                --i;
            }
            SETMAX(i, 0);
            itemoffs = i;
            flag_rebuild = true;
        }
        uiobj_kbd_movey = 0;
        if (flag_rebuild) {
            uiobj_table_clear();
            lbxfont_select(lbxfont_get_current_fontnum(), lbxfont_get_current_fonta2(), fonta2b, 0);
            *selptr = -1;
            if ((!condtbl) || condtbl[itemoffs]) {
                *selptr = itemoffs;
            } else {
                int i = itemoffs;
                while (i <= (itemoffs + linenum)) {
                    if ((!condtbl) || condtbl[i]) {
                        *selptr = i;
                        break;
                    }
                    ++i;
                }
            }
            s = &strtbl[itemoffs];
            linei = 0;
            ty = y + dy;
            for (itemi = itemoffs; (itemi < itemnum) && (linei < linenum); ++itemi, ++linei, ++s, ty += dy) {
                uiobj_add_ta(x, ty, w, *s, (!condtbl) || condtbl[itemi], selptr, itemi, subtype, sp0p, sp0v, sp1, sp2, sp3, MOO_KEY_UNKNOWN, helpid);
            }
            lbxfont_select(lbxfont_get_current_fontnum(), lbxfont_get_current_fonta2(), fonta4, 0);
            oi_title = uiobj_add_ta(x, y, w, title, false, &v18, 1, 0, 0, 0, 0, 0, 0, MOO_KEY_UNKNOWN, uiobj_help_id);
            upvar = (itemoffs == 0) ? 1 : 0;
            dnvar = (itemi >= itemnum) ? 1 : 0;
            oi_up = uiobj_add_t2(upx, upy, "", uplbx, &upvar, MOO_KEY_PAGEUP, -1);
            oi_dn = uiobj_add_t2(dnx, dny, "", dnlbx, &dnvar, MOO_KEY_PAGEDOWN, -1);
        }
        if (uiobj_hmm8 != 0) {
            int oi2;
            oi2 = uiobj_at_cursor();
            if (oi2 > 0) {
                *selptr = uiobj_tbl[oi2].ta.z18;
            }
        }
        uiobj_do_callback();
        ui_palette_set_n();
        uiobj_finish_frame();
        if (!flag_copy_buf) {
            ui_draw_copy_buf();
            flag_copy_buf = true;
        }
        ui_delay_ticks_or_click(uiobj_delay);
    }
    uiobj_table_clear();
    uiobj_flag_select_list_active = false;
    uiobj_hmm8 = 1;
    uiobj_flag_select_list_multipage = false;
    mouse_getclear_click_hw();
    mouse_getclear_click_sw();
    if (oi < 0) {
        *selptr = curval;
        return -1;
    }
    return oi + itemoffs - 1;
}

bool uiobj_read_str(int x, int y, int w, char *buf, int max_chars, uint8_t rcolor, bool alignr, uint16_t z1e, const uint8_t *ctbl, int16_t helpid)
{
    char strbuf[64];
    uint16_t fonth, v4 = 0, vc = 0, va;
    int si, di;
    bool flag_done = false, flag_quit = false;
    mookey_t key = 0;
    uiobj_t *p;

    uiobj_table_clear();
    if (1/*mouse_flag_initialized*/) {
        while (mouse_buttons) {
            hw_event_handle();
        }
        mouse_getclear_click_hw();
        mouse_getclear_click_sw();
    }
    uiobj_set_downcount(1);
    {
        uiobj_id_t oi = uiobj_add_textinput(x, y, w, buf, max_chars, rcolor, alignr, z1e, ctbl, MOO_KEY_UNKNOWN, helpid);
        uiobj_focus_oi = oi;
        p = &uiobj_tbl[oi];
    }
    fonth = lbxfont_get_height();
    strcpy(strbuf, buf);
    si = strlen(strbuf);
    if (lbxfont_calc_str_width(strbuf) >= w) {
        strbuf[0] = 0;
        si = 0;
    }
    di = si;
    if (di > max_chars) {
        di = max_chars;
    }
    uiobj_handle_t4_sub2(p, di, vc, strbuf);

    while ((key != MOO_KEY_RETURN) && !flag_done) {
        uint32_t keyp;
        bool flag_ok;
        char c;
        while (!kbd_have_keypress() && !flag_done) {
            if ((1/*mouse_flag_initialized*/) && (mouse_buttons || mouse_getclear_click_hw())) {
                flag_done = true;
                break;
            }
            if (++vc >= ((fonth << 1) - 1)) { vc = 0; }
            uiobj_handle_t4_sub2(p, di, vc, strbuf);
        }
        if (flag_done) {
            break;
        }
        keyp = kbd_get_keypress();
        key = KBD_GET_KEY(keyp);
        c = KBD_GET_CHAR(keyp);
        switch (key) {
            case MOO_KEY_BACKSPACE:
                if (v4 == 0) {
                    strbuf[0] = '\0';
                    si = di = 0;
                    vc = 0;
                    v4 = 1;
                } else if (si > 0) {
                    if (di >= si) {
                        --si;
                        strbuf[si] = '\0';
                        --di;
                        vc = 0;
                    } else if (di > 0) {
                        va = di;
                        while (va < si) {
                            strbuf[va - 1] = strbuf[va];
                            ++va;
                        }
                        --si;
                        --di;
                    }
                    strbuf[si] = '\0';
                }
                break;
            case MOO_KEY_DELETE:
                if ((si > 0) && (di < si)) {
                    va = di;
                    while (va < si) {
                        strbuf[va] = strbuf[va + 1];
                        ++va;
                    }
                    --si;
                    vc = 0;
                    strbuf[si] = '\0';
                }
                break;
            case MOO_KEY_LEFT:
                v4 = 1;
                if (di > 0) {
                    --di;
                    vc = 0;
                }
                break;
            case MOO_KEY_RIGHT:
                if ((di < max_chars) && (di < si)) {
                    ++di;
                    vc = 0;
                    if (di >= si) {
                        strbuf[si] = ' ';
                        strbuf[si + 1] = '\0';
                        if ((di >= max_chars) || (lbxfont_calc_str_width(strbuf) > w)) {
                            --di;
                        }
                        strbuf[si] = '\0';
                    }
                }
                break;
            case MOO_KEY_ESCAPE:
                flag_done = true;
                flag_quit = true;
                break;
            default:
                flag_ok = false;
                if (0
                  || ((c >= 'A') && (c < ']'))
                  || ((c >= 'a') && (c < '{'))
                  || ((c >= '-') && (c < ';'))
                  || (c == ' ') || (c == '-')
                ) {
                    flag_ok = true;
                }
                if (flag_ok) {
                    v4 = 1;
                    strbuf[si] = c;
                    strbuf[si + 1] = '\0';
                    if ((si < max_chars) && (lbxfont_calc_str_width(strbuf) <= w)) {
                        strbuf[si] = '\0';
                        if (di < si) {
                            va = si;
                            while (va > di) {
                                strbuf[va] = strbuf[va - 1];
                                --va;
                            }
                            ++si;
                            strbuf[di] = c;
                            ++di;
                        } else {
                            strbuf[si] = c;
                            ++si;
                            strbuf[si] = ' ';
                            strbuf[si + 1] = '\0';
                            if ((si < max_chars) && (lbxfont_calc_str_width(strbuf) <= w)) {
                                ++di;
                            }
                        }
                        strbuf[si] = '\0';
                        vc = 0;
                    } else {
                        strbuf[si] = '\0';
                    }
                }
                break;
        }
        uiobj_handle_t4_sub2(p, di, vc, strbuf);
    }
    strcpy(buf, strbuf);
    if (flag_done != 0) /*&& (mouse_flag_initialized)*/ {
        while (mouse_buttons) {
            hw_event_handle();
        }
    }
    /* TODO ui_cursor_erase_front(); */
    uiobj_focus_oi = UIOBJI_ESC;
    uiobj_table_clear();
    mouse_getclear_click_hw();
    mouse_getclear_click_sw();
    return !flag_quit;
}

void uiobj_input_flush(void)
{
    uiobj_clicked_oi = UIOBJI_NONE;
    while (kbd_have_keypress()) {
        kbd_get_keypress();
    }
    while (mouse_buttons) {
        uiobj_finish_callback_delay_stored();
    }
}

void uiobj_input_wait(void)
{
    bool got_any = false, got_mb = false;
    uiobj_input_flush();
    while (!got_any) {
        if (mouse_buttons || mouse_getclear_click_hw()) {
            got_any = true;
            got_mb = true;
        }
        if (kbd_have_keypress()) {
            kbd_get_keypress();
            got_any = true;
            mouse_getclear_click_hw();
        }
        uiobj_finish_callback_delay_stored();
    }
    if (got_mb) {
        while (mouse_buttons) {
            uiobj_finish_callback_delay_stored();
        }
    }
    mouse_getclear_click_hw();
    mouse_getclear_click_sw();
}
