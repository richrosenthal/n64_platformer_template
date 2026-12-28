// hud: words drawn flat on the screen, on top of the 3D world.
// (HUD is short for "heads-up display".)
#pragma once
#include "game.h"

void hud_init(void);
void hud_start(void);                    // Call it after all the 3D drawing.
void hud_count(const char *name, int found, int total);   // Top left.
void hud_prompt(const char *words);                       // Bottom middle.

// A speech box. "words" works like printf: %d becomes the next number.
void hud_speech(const char *speaker, const char *words, ...);
