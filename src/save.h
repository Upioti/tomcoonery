// What he remembers between runs, kept in raccoon.ini: %APPDATA%\Tomcoonery on
// Windows, ~/Library/Application Support/Tomcoonery on macOS.
#pragma once
#include "rig.h"
#include <stdint.h>

typedef struct {
    char name[40];                     // UTF-8
    Look look;
    int size, volume, mischief, lang;  // size 0-3, volume 0-2, mischief CALM..MENACE
    uint32_t hats;                     // bit per hat found
    uint16_t loot[LOOT];               // times each thing was found
    int cotton;                        // lessons learned about cotton candy
    uint32_t rare_seen;
    bool seen_burrow;
} Save;

extern Save save;
void save_load(void);
void save_write(void);
bool autostart_get(void);             // starts when you log in; provided by the platform
void autostart_set(bool on);
