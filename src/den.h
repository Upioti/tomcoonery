// The burrow: a cutaway of his home, and where you dress him and change settings.
#pragma once
#include <windows.h>
#include <stdbool.h>

void den_init(HINSTANCE inst);
void den_open(void);
void den_open_later(float secs);
void den_tick(float dt);
bool den_is_open(void);
bool den_owns(HWND h);

// provided by main.c
void app_sound(int id);
void app_settings_changed(void);
void app_den_opened(void);
void app_den_closed(void);
