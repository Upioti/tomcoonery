// Every hand-drawn sprite, as text. See art.c.
#pragma once
extern const char ART_HEAD[], ART_HEAD_BACK[], ART_EAR[], ART_EAR_FLAT[];
extern const char ART_EYE[], ART_EYE_WIDE[], ART_EYE_BLINK[], ART_EYE_HAPPY[], ART_EYE_SLEEP[], ART_EYE_DIZZY[], ART_EYE_SQUINT[];
extern const char ART_MOUTH_O[], ART_MOUTH_SMILE[], ART_MOUTH_CHEW[], ART_MOUTH_FLAT[], ART_MOUTH_WHISTLE[];

typedef struct { const char *art; int sit, dx; } Hat;   // sit: head row the brim rests on
typedef struct { const char *front; int dy, dx; } Neck;

enum { HAT_NONE, HAT_BEANIE, HAT_STRAW, HAT_PARTY, HAT_FLOWER, HAT_BOAT, HAT_CONE, HAT_PAN,
    HAT_MUSHROOM, HAT_CROWN, HAT_TOP, HAT_PROP, HAT_FROG, HAT_NIGHT, HAT_EGG, HAT_PIGEON, HATS };
enum { NECK_NONE, NECK_SCARF, NECK_BOWTIE, NECK_BANDANA, NECK_TIE, NECK_BELL, NECK_LEI, NECKS };
enum { LOOT_SOCK, LOOT_SOCK2, LOOT_BOOT, LOOT_SPOON, LOOT_SEMI, LOOT_KEY, LOOT_DUCK, LOOT_BONE,
    LOOT_MARBLE, LOOT_FLOPPY, LOOT_COOKIE, LOOT_USB, LOOT_BULB, LOOT_MUG, LOOT_CACTUS, LOOT_TEAPOT,
    LOOT_GEM, LOOT_PIZZA, LOOT_ALARM, LOOT_CURSOR, LOOT_MAIL, LOOT_TROPHY, LOOT_ESC, LOOT_MOON, LOOT };

extern const Hat hats[HATS];
extern const Neck necks[NECKS];
extern const char *const loot_art[LOOT];

extern const char
    ART_BROOM[],
    ART_BROOM_STRAW[],
    ART_LAPTOP[],
    ART_GLASSES[],
    ART_BOX[],
    ART_BALLOON[],
    ART_UMBRELLA[],
    ART_BOOMBOX[],
    ART_TENT[],
    ART_FIRE1[],
    ART_FIRE2[],
    ART_MALLOW[],
    ART_BOWL[],
    ART_COTTON[],
    ART_BERRY[],
    ART_DONUT[],
    ART_SACK[],
    ART_BRIEFCASE[],
    ART_FISH[],
    ART_HEART[],
    ART_NOTE1[],
    ART_NOTE2[],
    ART_Z[],
    ART_STAR[],
    ART_SWEAT[],
    ART_PUFF1[],
    ART_PUFF2[],
    ART_CRUMB[],
    ART_BUBBLE[],
    ART_SYM_BANG[],
    ART_SYM_WHAT[],
    ART_SYM_DOTS[],
    ART_SYM_HEART[],
    ART_SYM_X[],
    ART_SYM_FISH[],
    ART_SYM_BULB[],
    ART_SYM_MOON[],
    ART_TINY[],
    ART_RECEIPT[],
    ART_UFO[],
    ART_BALLOON_S[],
    ART_COTTON_S[],
    ART_PAW[],
    ART_PIGEON[],
    ART_BOBBER[];
