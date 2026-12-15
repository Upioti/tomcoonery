// The right-click menu: a little paper card he holds up for you.
#pragma once
#include <windows.h>
#include <stdbool.h>
#include "rig.h"

enum { MENU_OPEN = 1, MENU_BERRY, MENU_DONUT, MENU_COTTON, MENU_HOME, MENU_SOUND, MENU_QUIT };

typedef struct { bool at_home, can_snack, sound; Look look; } MenuInfo;

void menu_init(HINSTANCE inst);
void menu_open(int x, int y, const MenuInfo *info);
void menu_close(void);
void menu_tick(float dt);
bool menu_is_open(void);
bool menu_owns(HWND h);

// provided by main.c
void app_menu(int id, int x, int y);
