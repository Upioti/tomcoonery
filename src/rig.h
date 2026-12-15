// The raccoon puppet. Head, ears, hats and props are drawn sprites; body, limbs
// and tail are posed shapes rasterised at the same resolution.
#pragma once
#include "gfx.h"
#include "art.h"

enum { EYE_OPEN, EYE_BLINK, EYE_HAPPY, EYE_WIDE, EYE_SLY, EYE_SAD, EYE_DIZZY, EYE_SLEEP, EYE_SQUINT };
enum { MOUTH_NONE, MOUTH_O, MOUTH_SMILE, MOUTH_CHEW, MOUTH_FLAT, MOUTH_WHISTLE };
enum { EAR_UP, EAR_FLAT };

typedef struct { float x, y; } V2;

typedef struct {
    V2 hip;                // body centre, relative to the feet line, y negative is up
    float lean;            // shoulders offset in x
    float squash;          // + is flatter
    V2 head;               // extra head offset
    V2 foot[2], hand[2];   // far, near
    int eyes, mouth, ears;
    int lookx, looky;      // -1..1
    float hatlift;         // hat floats off when falling
    float rot;             // whole-puppet rotation, radians
    bool hands_front;      // both arms over the body (holding something)
    bool from_behind;      // climbing: no face
} Pose;

enum { FURS = 8, ACCENTS = 8 };
typedef struct { int fur, hat, neck, accent; } Look;

#define TAIL_N 9
typedef struct { V2 p[TAIL_N], v[TAIL_N]; bool live; } Tail;

void rig_palette(Pal *p, const Look *l);
u32 fur_colour(int fur, int tone);      // tone 1..4
u32 accent_colour(int accent);
// Moves the tail one tick. root/pull are in art pixels, facing-right space.
void tail_step(Tail *t, V2 root, float angle, float curl, V2 pull, float dt, float floor_y);
// Draws with the feet line centred on (ox, oy), facing right.
void rig_draw(Canvas *c, const Pose *p, const Tail *t, const Look *l, int ox, int oy);
Pose pose_stand(void);
V2 pose_tail_root(const Pose *p);
