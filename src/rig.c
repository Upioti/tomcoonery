#include "rig.h"
#include <math.h>
#include <string.h>

// dark, mid, light, cream, mask, nose
static const u32 furs[FURS][6] = {
    {0x55505F,0x8C8592,0xB0A7AC,0xF6EEDF,0x2F2B37,0xD47A70}, // classic
    {0x97593F,0xC98358,0xDDA177,0xF8E8CF,0x56342F,0x8C4444}, // cinnamon
    {0x34354B,0x50526C,0x6A6C86,0xC9CBDA,0x20202F,0xB9728A}, // midnight
    {0xC9B59B,0xEADBC2,0xF5EAD6,0xFFFBF1,0x9C8270,0xE48C86}, // oat milk
    {0x8C4A38,0xC7623F,0xDE8351,0xFBE9D2,0x4A2A2C,0x2F2630}, // red panda
    {0x4E7389,0x79A6B5,0x9AC2C9,0xEEF3E6,0x2F4658,0xE08A7B}, // blueberry
    {0xB56F80,0xE2A0A4,0xF0BDBA,0xFFF1E6,0x78465C,0xC4546B}, // strawberry
    {0x66805A,0x95AE78,0xB2C693,0xF4EFD3,0x3D4F40,0xDB8B62}, // matcha
};
static const u32 accents[ACCENTS][2] = {
    {0xD9604F,0xA94448},{0xEB9A5B,0xC77547},{0xF4CD66,0xD39F48},{0x86AE6E,0x57835C},
    {0x74A3C4,0x4C729A},{0x9483B8,0x675985},{0xF0B0A8,0xD3838A},{0xFBF6EA,0xD2C7B8},
};
u32 fur_colour(int f, int tone) { return 0xFF000000u | furs[f][tone - 1]; }
u32 accent_colour(int a) { return 0xFF000000u | accents[a][0]; }

void rig_palette(Pal *p, const Look *l) {
    *p = base_pal;
    for (int i = 0; i < 6; i++) p->c['1' + i] = 0xFF000000u | furs[l->fur][i];
    p->c['A'] = 0xFF000000u | accents[l->accent][0];
    p->c['a'] = 0xFF000000u | accents[l->accent][1];
}

Pose pose_stand(void) {
    Pose p = {0};
    p.hip = (V2){ 0, -9 };
    p.foot[0] = (V2){ -3, 0 }; p.foot[1] = (V2){ 3, 0 };
    p.hand[0] = (V2){ 5, -7 }; p.hand[1] = (V2){ -5, -7 };
    return p;
}
V2 pose_tail_root(const Pose *p) { return (V2){ p->hip.x - 5, p->hip.y + 3.5f }; }

void tail_step(Tail *t, V2 root, float ang, float curl, V2 pull, float dt, float floor_y) {
    const float seg = 2.5f;
    if (!t->live) {
        V2 q = root; float a = ang;
        for (int i = 0; i < TAIL_N; i++) { t->p[i] = q; t->v[i] = (V2){0}; q.x += cosf(a) * seg; q.y += sinf(a) * seg; a += curl; }
        t->live = true;
    }
    t->p[0] = root;
    float a = ang;
    for (int i = 1; i < TAIL_N; i++, a += curl) {
        V2 want = { t->p[i-1].x + cosf(a) * seg, t->p[i-1].y + sinf(a) * seg };
        float k = 150 - i * 9, d = 13;
        t->v[i].x += ((want.x - t->p[i].x) * k - t->v[i].x * d + pull.x * (.4f + i * .1f)) * dt;
        t->v[i].y += ((want.y - t->p[i].y) * k - t->v[i].y * d + pull.y * (.4f + i * .1f)) * dt;
        t->p[i].x += t->v[i].x * dt; t->p[i].y += t->v[i].y * dt;
        float dx = t->p[i].x - t->p[i-1].x, dy = t->p[i].y - t->p[i-1].y, l = sqrtf(dx*dx + dy*dy);
        if (l < .01f) l = .01f;
        t->p[i].x = t->p[i-1].x + dx / l * seg; t->p[i].y = t->p[i-1].y + dy / l * seg;
        if (t->p[i].y > floor_y - 2.5f) { t->p[i].y = floor_y - 2.5f; t->v[i].y = 0; }
    }
}

static void draw_tail(Canvas *c, const Tail *t, const Pal *p, int ox, int oy) {
    static const float r[TAIL_N] = { 1.8f, 2.4f, 3.1f, 3.6f, 3.9f, 3.9f, 3.6f, 2.9f, 1.9f };
    // interpolate along the chain so the rings stay crisp at any bend
    int n = (TAIL_N - 1) * 5;
    for (int s = 0; s <= n; s++) {
        float u = (float)s / 5; int i = (int)u; float f = u - i;
        if (i >= TAIL_N - 1) { i = TAIL_N - 2; f = 1; }
        float x = t->p[i].x + (t->p[i+1].x - t->p[i].x) * f, y = t->p[i].y + (t->p[i+1].y - t->p[i].y) * f;
        float rr = r[i] + (r[i+1] - r[i]) * f;
        bool dark = s > n - 7 || (s / 6) % 2 == 1;
        ellipse(c, ox + x, oy + y, rr, rr, p->c[dark ? '1' : '3']);
    }
}

static void arm(Canvas *c, V2 sh, V2 h, const Pal *p, int ox, int oy, char tone) {
    V2 m = { (sh.x + h.x) / 2, (sh.y + h.y) / 2 };
    float dx = h.x - sh.x, dy = h.y - sh.y, l = sqrtf(dx*dx + dy*dy), sag = l < 8 ? (8 - l) * .35f : 0;
    m.y += sag; m.x -= sag * .6f;
    limb(c, ox + sh.x, oy + sh.y, ox + m.x, oy + m.y, 1.7f, p->c[(int)tone]);
    limb(c, ox + m.x, oy + m.y, ox + h.x, oy + h.y, 1.5f, p->c[(int)tone]);
    ellipse(c, ox + h.x, oy + h.y, 1.8f, 1.8f, p->c['5']);
}
static void leg(Canvas *c, V2 hip, V2 f, const Pal *p, int ox, int oy, char tone) {
    limb(c, ox + hip.x, oy + hip.y, ox + f.x, oy + f.y - 2, 2.1f, p->c[(int)tone]);
    int fx = (int)roundf(ox + f.x), fy = (int)roundf(oy + f.y);
    rect(c, fx - 2, fy - 2, 5, 2, p->c['5']);
    rect(c, fx - 1, fy - 3, 3, 1, p->c['5']);
}

static void draw_eyes(Canvas *c, int x, int y, const Pose *p, const Pal *pal) {
    static const char *flat[] = {
        [EYE_BLINK] = ART_EYE_BLINK, [EYE_HAPPY] = ART_EYE_HAPPY, [EYE_SLEEP] = ART_EYE_SLEEP,
        [EYE_DIZZY] = ART_EYE_DIZZY, [EYE_SQUINT] = ART_EYE_SQUINT,
    };
    int ex[2] = { x + 6, x + 15 }, ey = y + 6;
    for (int i = 0; i < 2; i++) {
        if (p->eyes != EYE_OPEN && p->eyes != EYE_WIDE && p->eyes != EYE_SLY && p->eyes != EYE_SAD) {
            sprite(c, flat[p->eyes], ex[i], ey, pal, p->eyes == EYE_SQUINT && i == 1);
            continue;
        }
        bool wide = p->eyes == EYE_WIDE;
        if (wide) { put(c, ex[i] + 1, ey - 3, pal->c['4']); put(c, ex[i] + 2, ey - 3, pal->c['4']); }   // brows up
        u32 ink = pal->c['K'];
        sprite(c, wide ? ART_EYE_WIDE : ART_EYE, ex[i], ey - wide, pal, false);
        if (wide) rect(c, ex[i] + 2 + p->lookx, ey + 1 + p->looky, 2, 2, ink);
        else {
            rect(c, ex[i] + 1 + p->lookx, ey + 1 + p->looky, 2, 3, ink);
        }
        if (p->eyes == EYE_SLY) rect(c, ex[i], ey, 4, 2, pal->c['5']);
        if (p->eyes == EYE_SAD) {                       // brows climb up the middle
            rect(c, ex[i], ey - 2, 4, 1, pal->c['5']);
            put(c, i ? ex[i] : ex[i] + 3, ey - 3, pal->c['4']); put(c, i ? ex[i] + 1 : ex[i] + 2, ey - 2, pal->c['4']);
        }
        if (p->eyes == EYE_SAD) { put(c, ex[i] + (i ? 3 : 0), ey, pal->c['5']); put(c, ex[i] + (i ? 2 : 1), ey, pal->c['5']); put(c, ex[i] + (i ? 3 : 0), ey + 1, pal->c['5']); }
    }
}

static void draw_head(Canvas *c, const Pose *p, const Look *l, const Pal *pal, int x, int y) {
    const char *ear = p->ears == EAR_FLAT ? ART_EAR_FLAT : ART_EAR;
    int drop = p->ears == EAR_FLAT ? 3 : 0;
    sprite(c, ear, x + 1 - (drop ? 2 : 0), y - 4 + drop, pal, false);
    sprite(c, ear, x + 16 + (drop ? 2 : 0), y - 4 + drop, pal, true);
    if (p->from_behind) { sprite(c, ART_HEAD_BACK, x, y, pal, false); }
    else {
        sprite(c, ART_HEAD, x, y, pal, false);
        draw_eyes(c, x, y, p, pal);
        static const char *mouths[] = { 0, ART_MOUTH_O, ART_MOUTH_SMILE, ART_MOUTH_CHEW, ART_MOUTH_FLAT, ART_MOUTH_WHISTLE };
        if (p->mouth) sprite(c, mouths[p->mouth], x + 12, y + 14, pal, false);
    }
    if (l->hat) {
        const Hat *h = &hats[l->hat];
        int w, hh; sprite_size(h->art, &w, &hh);
        sprite(c, h->art, x + 12 - w / 2 + h->dx, y + h->sit - hh - (int)roundf(p->hatlift), pal, false);
    }
}

void rig_draw(Canvas *c, const Pose *p, const Tail *t, const Look *l, int ox, int oy) {
    Pal pal; rig_palette(&pal, l);
    float rx = 6.6f + p->squash * .8f, ry = 6.8f - p->squash * .7f;
    float hx = ox + p->hip.x, hy = oy + p->hip.y;
    float sx = p->hip.x + p->lean, sy = p->hip.y - 4 + p->squash * .6f;

    draw_tail(c, t, &pal, ox, oy);
    if (!p->hands_front) arm(c, (V2){ sx + 4, sy }, p->hand[0], &pal, ox, oy, '1');
    leg(c, (V2){ p->hip.x - 2.5f, p->hip.y + 4 }, p->foot[0], &pal, ox, oy, '1');
    leg(c, (V2){ p->hip.x + 2.5f, p->hip.y + 4 }, p->foot[1], &pal, ox, oy, '1');

    // body: shaded side first, lit side over it, belly last
    ellipse(c, hx, hy, rx, ry, pal.c['1']);
    ellipse(c, hx + p->lean * .7f, hy - 3, rx - 1.2f, ry - 1.5f, pal.c['2']);
    ellipse(c, hx + .8f, hy - .6f, rx - .7f, ry - .7f, pal.c['2']);
    if (!p->from_behind) ellipse(c, hx + 2, hy + 1, rx - 2.8f, ry - 2.2f, pal.c['4']);

    int headx = (int)roundf(ox + sx + p->head.x) - 12, heady = (int)roundf(oy + sy + p->head.y) - 17;
    // a raised arm goes up behind the head, not across the face
    bool up0 = p->hand[0].y < sy - 5, up1 = p->hand[1].y < sy - 5;
    if (p->hands_front && up0) arm(c, (V2){ sx + 4, sy + 1 }, p->hand[0], &pal, ox, oy, '1');
    if (up1) arm(c, (V2){ sx - 4, sy + 1 }, p->hand[1], &pal, ox, oy, '1');
    draw_head(c, p, l, &pal, headx, heady);
    if (l->neck) {
        const Neck *n = &necks[l->neck];
        int w, h; sprite_size(n->front, &w, &h);
        sprite(c, n->front, headx + 12 - w / 2 + n->dx, heady + n->dy, &pal, false);
    }
    if (p->hands_front && !up0) arm(c, (V2){ sx + 4, sy + 1 }, p->hand[0], &pal, ox, oy, '1');
    if (!up1) arm(c, (V2){ sx - 4, sy + 1 }, p->hand[1], &pal, ox, oy, '1');
}
