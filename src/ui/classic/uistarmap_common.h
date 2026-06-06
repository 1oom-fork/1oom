#ifndef INC_1OOM_UISTARMAP_COMMON_H
#define INC_1OOM_UISTARMAP_COMMON_H

#include "game.h"
#include "types.h"
#include "uidefs.h"
#include "uidraw.h"
#include "uiobj.h"

#define STARMAP_DELAY 3
#define STARMAP_SCROLLSTEP 10 * ui_starmap_scale

struct shipnon0_s {
    shipcount_t ships[NUM_SHIPDESIGNS];
    uint8_t type[NUM_SHIPDESIGNS];
    uint8_t num;    /* number of ship types on orbit with nonzero amount */
    bool have_reserve_fuel;
};

struct shipsel_s {
    shipcount_t ships[NUM_SHIPDESIGNS];
    uint8_t shiptypenon0numsel; /* number of ship types selected with nonzero amount */
    struct shipnon0_s sn0;
};

typedef enum { NO_MOVE, GOT_HYPERCOMM, ON_PLANET } can_move_t;

struct starmap_data_s {
    struct game_s *g;
    player_id_t api;
    int bottom_highlight;
    uiobj_id_t oi_gameopts;
    uiobj_id_t oi_design;
    uiobj_id_t oi_fleet;
    uiobj_id_t oi_map;
    uiobj_id_t oi_races;
    uiobj_id_t oi_planets;
    uiobj_id_t oi_tech;
    uiobj_id_t oi_next_turn;
    uiobj_id_t oi_tbl_stars[PLANETS_MAX];
    uiobj_id_t oi_ctrl_left;
    uiobj_id_t oi_ctrl_l2;
    uiobj_id_t oi_ctrl_right;
    uiobj_id_t oi_ctrl_r2;
    uiobj_id_t oi_ctrl_ul;
    uiobj_id_t oi_ctrl_ur;
    uiobj_id_t oi_ctrl_up;
    uiobj_id_t oi_ctrl_u2;
    uiobj_id_t oi_ctrl_dl;
    uiobj_id_t oi_ctrl_down;
    uiobj_id_t oi_ctrl_d2;
    uiobj_id_t oi_ctrl_dr;
    uiobj_id_t oi_tbl_enroute[FLEET_ENROUTE_MAX];
    uiobj_id_t oi_tbl_transport[TRANSPORT_MAX];
    uiobj_id_t oi_tbl_pl_stars[PLAYER_NUM][PLANETS_MAX];
    planet_id_t from;
    bool in_frange;
    struct shipsel_s ss;
    struct {
        uiobj_id_t oi_ship;
        uiobj_id_t oi_reloc;
        uiobj_id_t oi_trans;
        uiobj_id_t oi_tbl_slider[PLANET_SLIDER_NUM];
        uiobj_id_t oi_tbl_slider_lock[PLANET_SLIDER_NUM];
        uiobj_id_t oi_tbl_slider_minus[PLANET_SLIDER_NUM];
        uiobj_id_t oi_tbl_slider_plus[PLANET_SLIDER_NUM];
    } sm;   /* starmap_do */
    struct {
        int16_t num;
        bool other;
        bool blink;
    } tr;   /* trans */
    struct {
        player_id_t player;
        int yoff;
    } oe;   /* orbit_en */
    struct {
        can_move_t can_move;
    } en;   /* enroute */
};

static inline void ui_starmap_update_mouse_hover(struct starmap_data_s *d, uiobj_id_t oi)
{
    d->bottom_highlight = -1;
    if (oi == d->oi_gameopts) {
        d->bottom_highlight = 0;
    } else if (oi == d->oi_design) {
        d->bottom_highlight = 1;
    } else if (oi == d->oi_fleet) {
        d->bottom_highlight = 2;
    } else if (oi == d->oi_map) {
        d->bottom_highlight = 3;
    } else if (oi == d->oi_races) {
        d->bottom_highlight = 4;
    } else if (oi == d->oi_planets) {
        d->bottom_highlight = 5;
    } else if (oi == d->oi_tech) {
        d->bottom_highlight = 6;
    } else if (oi == d->oi_next_turn) {
        d->bottom_highlight = 7;
    }
}

#define STARMAP_UIOBJ_CLEAR_COMMON() \
    do { \
        d.oi_gameopts = UIOBJI_INVALID; \
        d.oi_design = UIOBJI_INVALID; \
        d.oi_fleet = UIOBJI_INVALID; \
        d.oi_map = UIOBJI_INVALID; \
        d.oi_races = UIOBJI_INVALID; \
        d.oi_planets = UIOBJI_INVALID; \
        d.oi_tech = UIOBJI_INVALID; \
        d.oi_next_turn = UIOBJI_INVALID; \
        for (planet_id_t i = PLANET_0; i < g->galaxy_stars; ++i) { \
            d.oi_tbl_stars[i] = UIOBJI_INVALID; \
        } \
        UIOBJI_SET_TBL_INVALID(d.oi_tbl_enroute); \
        UIOBJI_SET_TBL_INVALID(d.oi_tbl_transport); \
        for (planet_id_t i = PLANET_0; i < g->galaxy_stars; ++i) { \
            for (player_id_t j = PLAYER_0; j < g->players; ++j) { \
                d.oi_tbl_pl_stars[j][i] = UIOBJI_INVALID; \
            } \
        } \
        oi_scroll = UIOBJI_INVALID; \
        ui_starmap_clear_oi_ctrl(&d); \
    } while (0)

#define STARMAP_UIOBJ_FILL_FX() \
    do { \
        oi_f2 = uiobj_add_inputkey(MOO_KEY_F2); \
        oi_f3 = uiobj_add_inputkey(MOO_KEY_F3); \
        oi_f4 = uiobj_add_inputkey(MOO_KEY_F4); \
        oi_f5 = uiobj_add_inputkey(MOO_KEY_F5); \
        oi_f6 = uiobj_add_inputkey(MOO_KEY_F6); \
        oi_f7 = uiobj_add_inputkey(MOO_KEY_F7); \
        oi_f8 = uiobj_add_inputkey(MOO_KEY_F8); \
        oi_f9 = uiobj_add_inputkey(MOO_KEY_F9); \
        oi_f10 = uiobj_add_inputkey(MOO_KEY_F10); \
    } while (0)

#define STARMAP_UIOBJ_CLEAR_FX() \
    do { \
        oi_f2 = UIOBJI_INVALID; \
        oi_f3 = UIOBJI_INVALID; \
        oi_f4 = UIOBJI_INVALID; \
        oi_f5 = UIOBJI_INVALID; \
        oi_f6 = UIOBJI_INVALID; \
        oi_f7 = UIOBJI_INVALID; \
        oi_f8 = UIOBJI_INVALID; \
        oi_f9 = UIOBJI_INVALID; \
        oi_f10 = UIOBJI_INVALID; \
    } while (0)

extern const uint8_t colortbl_textbox[5];
extern const uint8_t colortbl_line_red[5];
extern const uint8_t colortbl_line_reloc[5];
extern const uint8_t colortbl_line_green[5];

extern int ui_starmap_scale;

struct gfx_aux_s;

static inline int ui_starmap_x_to_screen(uint16_t x)
{
    return (x - ui_data.starmap.x) * 2 + 6;
}

static inline int ui_starmap_y_to_screen(uint16_t y)
{
    return (y - ui_data.starmap.y) * 2 + 6;
}

extern void ui_starmap_set_scroll_pos(const struct game_s *g, int x, int y);
extern void ui_starmap_fill_oi_ctrl(struct starmap_data_s *d);
extern void ui_starmap_clear_oi_ctrl(struct starmap_data_s *d);
extern void ui_starmap_fill_oi_tbls(struct starmap_data_s *d);
extern void ui_starmap_fill_oi_tbl_stars(struct starmap_data_s *d);
extern void ui_starmap_fill_oi_tbl_stars_own(struct starmap_data_s *d, player_id_t owner);
extern void ui_starmap_add_oi_bottom_buttons(struct starmap_data_s *d);
extern void ui_starmap_handle_oi_ctrl(struct starmap_data_s *d, uiobj_id_t oi);
extern void ui_starmap_draw_clear(void);
extern void ui_starmap_set_limits(void);
extern void ui_starmap_draw_frame(int x, int y, uint8_t *data);
extern void ui_starmap_draw_frame_from(int x, int y, struct gfx_aux_s *aux);
extern void ui_starmap_print_str_center(int x, int y, const char *str);
extern void ui_starmap_draw_line(int x0, int y0, int x1, int y1, uint8_t color);
extern void ui_starmap_draw_line_ctbl(int x0, int y0, int x1, int y1, const uint8_t *colortbl, int colornum, int pos);
extern void ui_starmap_draw_basic(struct starmap_data_s *d);
extern void ui_starmap_draw_starmap(struct starmap_data_s *d);
extern void ui_starmap_draw_button_text(struct starmap_data_s *d, bool highlight);
extern void ui_starmap_sn0_setup(struct shipnon0_s *sn0, shipdesign_id_t sd_num, const shipcount_t *ships);
extern void ui_starmap_update_reserve_fuel(struct game_s *g, struct shipnon0_s *sn0, const shipcount_t *ships, player_id_t pi);
extern void ui_starmap_draw_planetinfo(const struct game_s *g, player_id_t api, planet_id_t planet_i);
extern void ui_starmap_draw_planetinfo_2(const struct game_s *g, int p1, int p2, planet_id_t planet_i);
extern int ui_starmap_newship_next(const struct game_s *g, player_id_t pi, int i);
extern int ui_starmap_newship_prev(const struct game_s *g, player_id_t pi, int i);
extern void ui_starmap_enable_layer(struct game_s *g, player_id_t api);
extern void ui_starmap_disable_layer(struct game_s *g, player_id_t api);
extern void ui_starmap_handle_oi_zoom(struct starmap_data_s *d);

#endif
