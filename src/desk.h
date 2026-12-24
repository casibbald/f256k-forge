/* The desktop: what is on it, what is chosen, what the keys and the mouse do. */
#ifndef DESK_H
#define DESK_H

#include "card.h"

/* Keys, as the K2's kernel gives them.  On its keyboard: BREAK is RUN STOP, BACKSPACE is BS, ENTER is
 * RETURN, HOME is CLR HOME, and ESC is SHIFT with RUN STOP. */
#define KEY_HOME        1
#define KEY_LEFT        2
#define KEY_BREAK       3
#define KEY_END         5
#define KEY_RIGHT       6
#define KEY_BACKSPACE   8
#define KEY_TAB         9
#define KEY_ENTER       13
#define KEY_DOWN        14
#define KEY_UP          16
#define KEY_ESC         27

/* What the machine must do after a key or a click */
#define DO_NOTHING      0
#define DO_RUN          1       /* the program desk_run_path() names */
#define DO_BASIC        2
#define DO_RESTART      3

void desk_start(void);          /* read the card and draw everything */
u8   desk_key(u8 key);
u8   desk_click(u8 x, u8 y);    /* at a character cell */
void desk_drag(u8 x, u8 y);     /* the button is still down */
void desk_drop(void);
void desk_clock(u8 hours, u8 minutes);
void desk_trouble(const char *title, const char *line);
const char *desk_run_path(void);

#endif
