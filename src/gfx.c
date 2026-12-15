#include "gfx.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

Pal base_pal;

Canvas canvas_new(int w, int h) { return (Canvas){ w, h, calloc((size_t)w * h, 4) }; }
void canvas_free(Canvas *c) { free(c->px); c->px = 0; }
void clear(Canvas *c) { memset(c->px, 0, (size_t)c->w * c->h * 4); }

void gfx_init(void) {
    static const struct { char k; u32 rgb; } t[] = {
        {'K',0x2B2A33},{'k',0x45424F},
        {'W',0xFBF6EA},{'w',0xDDD3C3},
        {'R',0xD9604F},{'r',0xA94448},
        {'O',0xEB9A5B},{'o',0xC77547},
        {'Y',0xF4CD66},{'y',0xD39F48},
        {'G',0x86AE6E},{'g',0x57835C},
        {'B',0x74A3C4},{'b',0x4C729A},
        {'P',0xF0B0A8},{'p',0xD3838A},
        {'V',0x9483B8},{'v',0x675985},
        {'T',0xAD7C52},{'t',0x7F5643},
        {'S',0xB1B7BA},{'s',0x7B828D},
        {'C',0xEEDDAC},{'c',0xD2BA82},
        {'H',0xC4E0E0},{'h',0x93BCC4},
    };
    for (unsigned i = 0; i < sizeof t / sizeof *t; i++) base_pal.c[(int)t[i].k] = 0xFF000000u | t[i].rgb;
}

static int ch(u32 c, int s) { return (c >> s) & 255; }
u32 mix(u32 a, u32 b, float t) {
    u32 o = 0xFF000000u;
    for (int s = 0; s <= 16; s += 8) o |= (u32)(ch(a, s) + (ch(b, s) - ch(a, s)) * t + .5f) << s;
    return o;
}
u32 shade(u32 c, float k) { return k < 0 ? mix(c, 0xFF3A2F4A, -k) : mix(c, 0xFFFFF4DC, k); }

void rect(Canvas *c, int x, int y, int w, int h, u32 v) {
    for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) put(c, i, j, v);
}
void ellipse(Canvas *c, float cx, float cy, float rx, float ry, u32 v) {
    for (int y = (int)floorf(cy - ry); y <= (int)ceilf(cy + ry); y++)
        for (int x = (int)floorf(cx - rx); x <= (int)ceilf(cx + rx); x++) {
            float dx = (x + .5f - cx) / rx, dy = (y + .5f - cy) / ry;
            if (dx * dx + dy * dy <= 1) put(c, x, y, v);
        }
}
void limb(Canvas *c, float x0, float y0, float x1, float y1, float r, u32 v) {
    float dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy;
    int ax = (int)floorf(fminf(x0, x1) - r), bx = (int)ceilf(fmaxf(x0, x1) + r);
    int ay = (int)floorf(fminf(y0, y1) - r), by = (int)ceilf(fmaxf(y0, y1) + r);
    for (int y = ay; y <= by; y++) for (int x = ax; x <= bx; x++) {
        float px = x + .5f - x0, py = y + .5f - y0;
        float t = l2 > 0 ? (px * dx + py * dy) / l2 : 0;
        t = t < 0 ? 0 : t > 1 ? 1 : t;
        px -= dx * t; py -= dy * t;
        if (px * px + py * py <= r * r) put(c, x, y, v);
    }
}
void line(Canvas *c, int x0, int y0, int x1, int y1, u32 v) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, e = dx + dy;
    for (;;) {
        put(c, x0, y0, v);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * e;
        if (e2 >= dy) { e += dy; x0 += sx; }
        if (e2 <= dx) { e += dx; y0 += sy; }
    }
}

void sprite_size(const char *s, int *w, int *h) {
    int x = 0; *w = 0; *h = 1;
    for (; *s; s++) if (*s == '\n') { ++*h; x = 0; } else if (++x > *w) *w = x;
}
static void sprite_any(Canvas *c, const char *s, int x, int y, const Pal *p, bool flip, u32 solid) {
    int w, h, i = 0; sprite_size(s, &w, &h);
    for (; *s; s++) {
        if (*s == '\n') { i = 0; y++; continue; }
        if (*s != '.' && *s != ' ') put(c, flip ? x + w - 1 - i : x + i, y, solid ? solid : p->c[(int)*s & 127]);
        i++;
    }
}
void sprite(Canvas *c, const char *s, int x, int y, const Pal *p, bool flip) { sprite_any(c, s, x, y, p, flip, 0); }
void silhouette(Canvas *c, const char *s, int x, int y, u32 v) { sprite_any(c, s, x, y, 0, false, v); }
void sprite_mid(Canvas *c, const char *s, int cx, int bottom, const Pal *p, bool flip) {
    int w, h; sprite_size(s, &w, &h);
    sprite(c, s, cx - w / 2, bottom - h, p, flip);
}

void outline(Canvas *c, u32 v) {
    u32 mark = 0x01000000u;                            // not a colour anything else uses
    for (int y = 0; y < c->h; y++) for (int x = 0; x < c->w; x++) {
        if (get(c, x, y)) continue;
        if (get(c, x - 1, y) >> 25 || get(c, x + 1, y) >> 25 || get(c, x, y - 1) >> 25 || get(c, x, y + 1) >> 25)
            put(c, x, y, mark);
    }
    for (int i = 0; i < c->w * c->h; i++) if (c->px[i] == mark) c->px[i] = v;
}
void rotate_into(Canvas *d, const Canvas *s, float cx, float cy, float a) {
    float co = cosf(a), si = sinf(a);
    for (int y = 0; y < d->h; y++) for (int x = 0; x < d->w; x++) {
        float dx = x + .5f - cx, dy = y + .5f - cy;
        d->px[y * d->w + x] = get(s, (int)floorf(cx + dx * co + dy * si), (int)floorf(cy - dx * si + dy * co));
    }
}
void flip_x(Canvas *c) {
    for (int y = 0; y < c->h; y++) {
        u32 *r = c->px + y * c->w;
        for (int a = 0, b = c->w - 1; a < b; a++, b--) { u32 t = r[a]; r[a] = r[b]; r[b] = t; }
    }
}
void blit(Canvas *d, const Canvas *s, int x, int y) {
    for (int j = 0; j < s->h; j++) for (int i = 0; i < s->w; i++) {
        u32 v = s->px[j * s->w + i];
        if (v) put(d, x + i, y + j, v);
    }
}
Box bounds(const Canvas *c) {
    Box b = { c->w, c->h, 0, 0 };
    for (int y = 0; y < c->h; y++) for (int x = 0; x < c->w; x++) if (c->px[y * c->w + x]) {
        if (x < b.x0) b.x0 = x;
        if (x >= b.x1) b.x1 = x + 1;
        if (y < b.y0) b.y0 = y;
        b.y1 = y + 1;
    }
    if (b.x1 <= b.x0) b = (Box){ 0, 0, 1, 1 };
    return b;
}
