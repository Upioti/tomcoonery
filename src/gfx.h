// Tiny software canvas. Everything is drawn at 1x "art pixels" and scaled up
// by a whole number when it reaches the screen.
#pragma once
#include <stdint.h>
#include <stdbool.h>

typedef uint32_t u32;
typedef uint8_t u8;

typedef struct { int w, h; u32 *px; } Canvas;          // 0xAARRGGBB, alpha is 0 or 255
typedef struct { u32 c[128]; } Pal;                    // sprite character -> colour
typedef struct { int x0, y0, x1, y1; } Box;            // half open

#define INK 0xFF2B2A33u

Canvas canvas_new(int w, int h);
void canvas_free(Canvas *c);
void clear(Canvas *c);

extern Pal base_pal;
void gfx_init(void);
u32 shade(u32 c, float k);                             // k<0 darker, k>0 lighter
u32 mix(u32 a, u32 b, float t);

static inline void put(Canvas *c, int x, int y, u32 v) {
    if ((unsigned)x < (unsigned)c->w && (unsigned)y < (unsigned)c->h) c->px[y * c->w + x] = v;
}
static inline u32 get(const Canvas *c, int x, int y) {
    return ((unsigned)x < (unsigned)c->w && (unsigned)y < (unsigned)c->h) ? c->px[y * c->w + x] : 0;
}
void rect(Canvas *c, int x, int y, int w, int h, u32 v);
void ellipse(Canvas *c, float cx, float cy, float rx, float ry, u32 v);
void limb(Canvas *c, float x0, float y0, float x1, float y1, float r, u32 v);
void line(Canvas *c, int x0, int y0, int x1, int y1, u32 v);

// Sprites are strings: rows separated by '\n', '.' or ' ' transparent, anything
// else is a palette character.
void sprite_size(const char *s, int *w, int *h);
void sprite(Canvas *c, const char *s, int x, int y, const Pal *p, bool flip);
void sprite_mid(Canvas *c, const char *s, int cx, int bottom, const Pal *p, bool flip);
void silhouette(Canvas *c, const char *s, int x, int y, u32 v);

void outline(Canvas *c, u32 v);                        // 1px ring around whatever is drawn
void rotate_into(Canvas *dst, const Canvas *src, float cx, float cy, float ang);
void flip_x(Canvas *c);
void blit(Canvas *dst, const Canvas *src, int x, int y);
Box bounds(const Canvas *c);

// Text
int text_w(const char *utf8);
void text(Canvas *c, const char *utf8, int x, int y, u32 v);
#define FONT_H 9
