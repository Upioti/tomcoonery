// Tomcoonery: a raccoon who lives on top of your windows.
// This file is the part that is the same everywhere: it asks the platform what
// the desktop looks like, hands the raccoon a picture of it, and shows what he
// draws in small windows. win32.c and mac.m do the talking to the OS.
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "plat.h"
#include "pet.h"
#include "sound.h"
#include "save.h"
#include "words.h"
#include "den.h"
#include "menu.h"

static World world;
static Pet pet, twin;
static bool twin_on, running = true, paused, grabbing, pressed;
static float press_x, press_y; static unsigned press_ms;
static struct { float x, y; double t; } trail[8]; static int trail_n;
static float quit_t = -1;
static double last, next_look, next_draw, next_top, next_busy, next_save;

// ---- the windows he is drawn in -------------------------------------------

typedef struct { PlatWin *w; bool shown; Box b; float ax; int S, dir; } Layer;
static Layer pet_layer, twin_layer, snack_layer;

static void layer_show(Layer *l, const Canvas *c, Box b, int S, int sx, int sy) {
    if (b.x1 <= b.x0 || b.y1 <= b.y0) return;
    pw_show(l->w, c, b, S, sx, sy);
    l->shown = true;
}
static void layer_hide(Layer *l) { if (l->shown) { pw_hide(l->w); l->shown = false; } }

// ---- the world as he sees it ----------------------------------------------

static bool live_window(intptr_t id, Area *out) { return plat_window_rect(id, out); }

static void look_around(void) {
    static PlatWindow wins[256]; static Area fronts[256];
    int nfront = 0;
    world.mons = plat_monitors(world.mon, 8); world.ledges = 0;
    for (int i = 0; i < world.mons; i++) {
        Area m = world.mon[i];
        world.ledge[world.ledges++] = (Ledge){ m.x0, m.x1, m.y1, 0, 0 };
    }
    int n = plat_windows(wins, 256);                    // front to back
    for (int w = 0; w < n; w++) {
        Area r = wins[w].r;
        float S = pet.S, y = r.y0;
        // the top edge, minus whatever sits in front of it
        float seg[16][2] = { { r.x0, r.x1 } }; int ns = 1;
        for (int i = 0; i < nfront && ns; i++) {
            Area f = fronts[i];
            if (f.y0 > y - 2 || f.y1 <= y - 2) continue;
            for (int s = 0; s < ns; s++) {
                float a = seg[s][0], b = seg[s][1];
                if (f.x1 <= a || f.x0 >= b) continue;
                seg[s][0] = a; seg[s][1] = f.x0;
                if (f.x1 < b && ns < 16) { seg[ns][0] = f.x1; seg[ns][1] = b; ns++; }
            }
        }
        if (nfront < 256) fronts[nfront++] = r;
        Area m = monitor_at(&world, (r.x0 + r.x1) / 2.f, y);
        if (y < m.y0 + 46 * S || y > m.y1 - 10 * S) continue;   // no headroom, or under the taskbar
        for (int s = 0; s < ns; s++) {
            float a = fmaxf(seg[s][0], m.x0), b = fminf(seg[s][1], m.x1);
            if (b - a >= 26 * S && world.ledges < 96) world.ledge[world.ledges++] = (Ledge){ a, b, y, wins[w].id, r.x0 };
        }
    }
    world.hour = plat_hour();
}

static int scale_at(float x, float y) {
    static const float base[4] = { 2, 3, 4, 5 };
    int s = (int)lroundf(base[save.size] * plat_scale_at(x, y));
    return s < 1 ? 1 : s;
}

// ---- him ------------------------------------------------------------------

static void sfx(int id) { sound_play(id, save.volume); }
static void got(int k) {
    if (k >= LOOT) { save.hats |= 1u << (k - LOOT); pet.hats_owned = save.hats; }
    else if (save.loot[k] < 9999) save.loot[k]++;
    save_write();
}
static void got_hat(int h) { if (!(save.hats >> h & 1)) { save.hats |= 1u << h; pet.hats_owned = save.hats; save_write(); } }
static void summon(void);

static void dress(void) {
    pet.look = save.look; pet.mischief = save.mischief; pet.cotton = save.cotton; pet.hats_owned = save.hats; pet.rare_seen = save.rare_seen;
    twin.look = save.look;
}

static void summon(void) {
    const Ledge *f = floor_at(&world, pet.x, pet.y);
    if (!f) return;
    pet_init(&twin, pet.S, plat_ms() | 1);
    twin.sfx = sfx; twin.got = got; twin.got_hat = got_hat; twin.summon = summon;
    twin.visitor = true; twin.other = &pet; pet.other = &twin; twin.look = pet.look;
    twin.hidden = false; twin.on = 0; twin.at = *f; twin.y = f->y;
    twin.dir = pet.x < (f->x0 + f->x1) / 2 ? -1 : 1;    // walks in from the far side
    twin.x = twin.dir > 0 ? f->x0 - 30 * pet.S : f->x1 + 30 * pet.S;
    pet_start(&twin, A_TWIN); twin.dur = 40;
    twin_on = true;
}

static void show(Pet *p, Layer *l) {
    static u32 px[CW * CH];
    Canvas c = { CW, CH, px };
    if (p->hidden) { layer_hide(l); return; }
    pet_draw(p, &c);
    Box b = bounds(&c);
    float ax = p->dir > 0 ? OX + .5f : CW - OX - .5f;
    layer_show(l, &c, b, p->S, (int)lroundf(p->x - (ax - b.x0) * p->S), (int)lroundf(p->y - (OY - b.y0) * p->S));
    l->b = b; l->ax = ax; l->S = p->S; l->dir = p->dir;
}
// Between drawings only the window moves, so he glides at the full frame rate.
static void glide(Pet *p, Layer *l) {
    if (!l->shown || p->hidden) return;
    if (p->dir != l->dir || p->S != l->S) { show(p, l); return; }
    pw_move(l->w, (int)lroundf(p->x - (l->ax - l->b.x0) * l->S), (int)lroundf(p->y - (OY - l->b.y0) * l->S));
}
static void show_snack(void) {
    if (!pet.snack) { layer_hide(&snack_layer); return; }
    static u32 px[16 * 16]; Canvas c = { 16, 16, px }; Pal pal; rig_palette(&pal, &pet.look);
    clear(&c); sprite_mid(&c, snack_art(pet.snack), 8, 15, &pal, false); outline(&c, INK);
    Box b = bounds(&c);
    layer_show(&snack_layer, &c, b, pet.S, (int)(pet.snackx - (8 - b.x0) * pet.S), (int)(pet.snacky - (16 - b.y0) * pet.S));
}

// ---- mouse ----------------------------------------------------------------

static void menu(void) {
    float x, y; plat_cursor(&x, &y);
    MenuInfo mi = { pet.at_home, !pet.hidden && !pet.snack, save.volume != 0, pet.look };
    menu_open((int)x, (int)y, &mi);
}

static int pet_input(PlatWin *w, const PlatEvent *e) {
    (void)w;
    float cx, cy; plat_cursor(&cx, &cy);
    switch (e->type) {
    case EV_DOWN:
        menu_close();
        pressed = true; grabbing = false; press_x = cx; press_y = cy; press_ms = plat_ms(); trail_n = 0;
        break;
    case EV_MOVE:
        if (!pressed) break;
        if (!grabbing && (fabsf(cx - press_x) > 5 || fabsf(cy - press_y) > 5)) {
            world.cx = cx; world.cy = cy; pet_grab(&pet, &world); grabbing = pet.act == A_HELD;
        }
        trail[trail_n % 8].x = cx; trail[trail_n % 8].y = cy; trail[trail_n % 8].t = plat_now(); trail_n++;
        break;
    case EV_UP: case EV_CANCEL:
        if (!pressed) break;
        pressed = false;
        if (grabbing) {
            float vx = 0, vy = 0; double t1 = plat_now();
            int last_i = (trail_n - 1) % 8;
            for (int i = 1; i < 8 && i < trail_n; i++) {        // velocity over the last ~80 ms
                int k = (trail_n - 1 - i) % 8;
                if (t1 - trail[k].t > .09 || t1 - trail[k].t <= 0) continue;
                vx = (trail[last_i].x - trail[k].x) / (float)(t1 - trail[k].t); vy = (trail[last_i].y - trail[k].y) / (float)(t1 - trail[k].t);
            }
            if (trail_n && t1 - trail[last_i].t > .08) vx = vy = 0;
            pet_release(&pet, &world, vx, vy, true);
        } else if (e->type == EV_UP && plat_ms() - press_ms < 600) pet_press(&pet, &world);
        grabbing = false;
        break;
    case EV_RUP: menu(); break;
    case EV_CURSOR: return pressed ? CUR_MOVE : CUR_HAND;
    }
    return 0;
}
static int bystander(PlatWin *w, const PlatEvent *e) { (void)w; return e->type == EV_CURSOR ? CUR_HAND : 0; }

// ---- what the menus and the burrow ask for ---------------------------------------

void app_menu(int id, int x, int y) {
    switch (id) {
    case MENU_OPEN: den_open(); break;
    case MENU_BERRY: case MENU_DONUT: case MENU_COTTON: {
        static const int kind[] = { SNACK_BERRY, SNACK_DONUT, SNACK_COTTON };
        Area a = monitor_at(&world, (float)x, (float)y);
        float sx = fminf(fmaxf((float)x, a.x0 + 20 * pet.S), a.x1 - 20 * pet.S);
        pet_snack(&pet, kind[id - MENU_BERRY], sx, (float)y); sfx(SFX_PLOP);
        break;
    }
    case MENU_HOME: if (pet.at_home) pet_come_back(&pet, &world); else pet_go_home(&pet); break;
    case MENU_SOUND: save.volume = save.volume ? 0 : 1; save_write(); if (save.volume) sfx(SFX_CLICK); break;
    case MENU_QUIT: if (pet.hidden) running = false; else { pet_quit(&pet); quit_t = 3; } break;
    }
}
void app_sound(int id) { sfx(id); }
void app_settings_changed(void) { dress(); save_write(); plat_tray_tip(save.name); }
void app_den_closed(void) { pet_come_back(&pet, &world); }
void app_den_opened(void) { if (!pet.hidden && pet.act != A_HOLE_IN) pet_go_home(&pet); }

void app_tray_click(void) { den_open(); }
void app_tray_picture(Canvas *c) {
    Pal pal; Look look = save.look; int w, h;
    rig_palette(&pal, &look); clear(c);
    sprite_size(ART_TINY, &w, &h);
    sprite(c, ART_TINY, (c->w - w) / 2, c->h - h - 2, &pal, false); outline(c, INK);
}
void app_tray_menu(void) { menu(); }
void app_desktop_changed(void) { look_around(); }
void app_save(void) { save_write(); }
bool app_running(void) { return running; }

// ---- life -------------------------------------------------------------------

void app_start(void) {
    gfx_init(); save_load();
    pet_layer.w = pw_new(PW_PET, pet_input, "");
    twin_layer.w = pw_new(PW_PET, bystander, "");
    snack_layer.w = pw_new(PW_PET, bystander, "");
    den_init(); menu_init();
    plat_tray_tip(save.name);

    float cx, cy; plat_cursor(&cx, &cy);
    pet_init(&pet, scale_at(cx, cy), plat_ms() | 1);
    pet.sfx = sfx; pet.got = got; pet.got_hat = got_hat; pet.summon = summon;
    dress();
    world.window = live_window; world.cx = cx; world.cy = cy;
    look_around();
    pet_enter(&pet, &world);
    if (!save.seen_burrow) { save.seen_burrow = true; save_write(); den_open_later(3.5f); }   // first time: show him around
    last = plat_now(); next_save = last + 120;
}

// One turn of his life. Returns how long the platform may sleep before the next.
double app_tick(void) {
    double t = plat_now(); float dt = (float)(t - last); last = t;
    if (t >= next_busy) {
        next_busy = t + 1;
        bool busy = plat_presenting();
        if (busy != paused) { paused = busy; if (busy) { layer_hide(&pet_layer); layer_hide(&twin_layer); layer_hide(&snack_layer); } }
    }
    bool still = pet_still(&pet) && !twin_on && !den_is_open() && !grabbing;
    if (!paused) {
        plat_cursor(&world.cx, &world.cy);
        if (t >= next_look) { next_look = t + (still ? .5 : .125); look_around(); }
        int S = scale_at(pet.x, pet.y - 10);
        if (S != pet.S && pet.on != OFF) pet.S = twin.S = S;
        pet_tick(&pet, &world, dt);
        save.cotton = pet.cotton; save.rare_seen = pet.rare_seen;
        if (twin_on) { pet_tick(&twin, &world, dt); if (twin.hidden) { twin_on = false; layer_hide(&twin_layer); pet.other = 0; } }
        if (quit_t >= 0 && ((quit_t -= dt) <= 0 || (pet.hidden && pet.act == A_AWAY))) running = false;
        if (t >= next_draw) {
            next_draw = t + (still ? .1 : 1 / 15.0);        // drawings change at 15 frames a second
            show(&pet, &pet_layer);
            if (twin_on) show(&twin, &twin_layer);
            show_snack();
        } else { glide(&pet, &pet_layer); if (twin_on) glide(&twin, &twin_layer); }
        if (t >= next_top && !menu_is_open()) { next_top = t + 2; pw_raise(pet_layer.w); }
    }
    den_tick(dt); menu_tick(dt);
    sound_tick();
    if (t >= next_save) { next_save = t + 300; save_write(); }

    return paused ? .5 : den_is_open() || menu_is_open() ? 1 / 30.0 : still ? .1 : 1 / 60.0;
}

void app_end(void) {
    save_write();
    sound_stop();
}
