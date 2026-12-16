// Everything the shared code needs from the operating system. win32.c and
// mac.m each provide all of it; nothing else in src/ includes an OS header.
//
// Coordinates are global, x right and y down, from the top-left of the main
// display. A "unit" is a physical pixel on Windows and a point on macOS.
#pragma once
#include "gfx.h"
#include "pet.h"
#include <stdio.h>

// ---- windows we draw into ---------------------------------------------------

typedef struct PlatWin PlatWin;

enum { PW_PET, PW_MENU, PW_DEN };               // pet: never takes focus; menu: on top, takes keys; den: an app window
enum { CUR_ARROW, CUR_HAND, CUR_MOVE };
enum { EV_MOVE, EV_LEAVE, EV_DOWN, EV_UP, EV_CANCEL, EV_RUP, EV_KEY, EV_CHAR, EV_CLOSE, EV_UNFOCUS, EV_CURSOR };
enum { KEY_ESC = 1, KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_TAB, KEY_BACKTAB, KEY_ENTER, KEY_SPACE };

typedef struct {
    int type;
    float x, y;        // window units from the window's top-left
    int key;           // EV_KEY
    unsigned ch;       // EV_CHAR: a UTF-16 unit; Enter is '\r', Esc 27, Backspace 8
} PlatEvent;

// The handler returns a CUR_ shape for EV_CURSOR and is otherwise ignored.
typedef int (*PlatHandler)(PlatWin *w, const PlatEvent *e);

PlatWin *pw_new(int kind, PlatHandler on, const char *title);
void pw_free(PlatWin *w);
// Shows region b of c with each art pixel k units wide, its top-left at (x, y).
// Alpha must be 0, 255, or (for black shadows) anything: colours are premultiplied.
void pw_show(PlatWin *w, const Canvas *c, Box b, int k, int x, int y);
void pw_move(PlatWin *w, int x, int y);
void pw_pos(PlatWin *w, int *x, int *y);
void pw_hide(PlatWin *w);
bool pw_visible(PlatWin *w);
void pw_focus(PlatWin *w);                      // bring to front and take the keyboard
bool pw_focused(PlatWin *w);
void pw_raise(PlatWin *w);                      // back on top of other always-on-top windows
void pw_title(PlatWin *w, const char *utf8);

// ---- the desktop ------------------------------------------------------------

typedef struct { Area r; intptr_t id; } PlatWindow;
int plat_monitors(Area *work, int max);         // work areas: no taskbar, menu bar or Dock
int plat_windows(PlatWindow *out, int max);     // other apps' windows he may stand on, front to back
bool plat_window_rect(intptr_t id, Area *out);  // false once it is gone, hidden or minimised
float plat_scale_at(float x, float y);          // 1 at 96 dpi on Windows; always 1 on macOS
Area plat_work_at(float x, float y);            // work area of the nearest monitor
bool plat_presenting(void);                     // a game, video or slideshow fills the screen
void plat_cursor(float *x, float *y);
int plat_hour(void);
double plat_now(void);                          // seconds
unsigned plat_ms(void);
void plat_tray_tip(const char *utf8);

// ---- files ------------------------------------------------------------------

bool plat_save_path(char *out, size_t n, bool make);   // UTF-8 path of raccoon.ini
FILE *plat_fopen(const char *utf8, const char *mode);
void plat_replace(const char *from, const char *to);

// ---- provided by app.c, called by the platform --------------------------------

void app_start(void);
double app_tick(void);                          // returns how long to sleep, in seconds
void app_end(void);
bool app_running(void);
void app_tray_click(void);
void app_tray_menu(void);
void app_tray_picture(Canvas *c);               // a tiny raccoon, for a tray that has no icon file
void app_desktop_changed(void);
void app_save(void);
