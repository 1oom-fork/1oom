#ifndef INC_1OOM_UI_FIX_H
#define INC_1OOM_UI_FIX_H

#include "types.h"

/* Fix cursor offset when navigating with cursor keys. */
extern bool ui_fix_cursor_nav_offset;

/* Empire tech report technology text fix (ENVIRON). */
extern bool ui_fix_empirereport_environ;

/* Fix the initial position of the planet list. */
extern bool ui_fix_planet_list_pos;

/* Adjust the position of the planet sliders to match the image. */
extern bool ui_fix_slider_pos;

/* Ind slider no longer shows 0.N/y when at max factories. */
extern bool ui_fix_slider_text_ind;

/* Fix displayed spy production to match actual. */
extern bool ui_fix_spy_cost;

/* Fix graphics bug with brighter stars drawn further away than dimmer ones. */
extern bool ui_fix_starmap_background;

/* Fix the excessive rendering of the grid outside the screen bounds. */
extern bool ui_fix_starmap_grid;

/* Fix out of range msg with 6 ships. */
extern bool ui_fix_starmap_oor_msg;

/* Fix displayed tech complete 1/2 probability. */
extern bool ui_fix_tech_complete_probability;

/* Allow navigation through objects with assigned hotkeys using the cursor keys. */
extern bool ui_qol_cursor_nav_all_obj;

/* Fix the button overlaps. */
extern bool ui_qol_design_no_overlap;

/* Add mouse areas for some hotkeys. */
extern bool ui_qol_extra_buttons;

/* Allow use of additional key bindings when expected */
extern bool ui_qol_extra_key_bindings;

/* Map screen shows current year. */
extern bool ui_qol_gmap_year;

/* Disable LMB in some inappropriate cases */
extern bool ui_qol_no_cancel_via_lmb;

/* Disable predefined mouse jump to Continue button. */
extern bool ui_qol_prebattle_no_setfocus;

/* Allow scrolling beyond map boundaries */
extern bool ui_qol_starmap_ext_scroll;

/* Move messages so that the selected star is always visible. */
extern bool ui_qol_starmap_msg_pos;

/* Disable question mark cursor. */
extern bool ui_qol_starmap_no_qmark_cursor;

/* Stars in nebulas get a purple instead of a red frame */
extern bool ui_qol_starmap_planet_neb;

/* Enable planet image button for all explored planets */
extern bool ui_qol_starmap_planet_pic;

/* Enable interactive area for map screen */
extern bool ui_qol_gmap_scroll;

extern void ui_enable_unofficial_1_3a(void);
extern void ui_enable_fix_android(void);
extern void ui_enable_fix_bugs(void);
extern void ui_enable_fix_qol(void);

#endif
