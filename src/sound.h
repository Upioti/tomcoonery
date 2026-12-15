// Every noise is synthesised when it is needed; there are no audio files.
#pragma once
#include <stdint.h>
enum { RATE = 22050 };
int16_t *sound_render(int id, int *samples);   // malloc'd, mono
void sound_play(int id, int volume);           // volume 0 off, 1 soft, 2 full
void sound_tick(void);                         // frees finished voices
void sound_stop(void);
