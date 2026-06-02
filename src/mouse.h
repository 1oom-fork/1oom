#ifndef INC_1OOM_MOUSE_H
#define INC_1OOM_MOUSE_H

#include "types.h"

#define MOUSE_SCREEN_W  (VGABUF_W * vgabuf_scale)
#define MOUSE_SCREEN_H  (VGABUF_H * vgabuf_scale)

#define MOUSE_BUTTON_MASK_LEFT  1
#define MOUSE_BUTTON_MASK_RIGHT 2

extern int mouse_buttons;
extern int mouse_stored_x;
extern int mouse_stored_y;
extern int mouse_click_buttons;

extern bool mouse_onscreen_xy(int mx, int my);
extern bool mouse_offscreen_xy(int mx, int my);

extern void mouse_set_xy_from_hw(int mx, int my);
extern void mouse_set_buttons_from_hw(int buttons);
extern void mouse_set_click_xy(int mx, int my);
extern void mouse_set_xy(int mx, int my);

extern int mouse_get_x(void);
extern int mouse_get_y(void);
extern int mouse_get_click_x(void);
extern int mouse_get_click_y(void);
extern bool mouse_getclear_click_hw(void);
extern bool mouse_getclear_click_sw(void);

#endif
