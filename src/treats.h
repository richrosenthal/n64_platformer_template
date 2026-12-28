// treats: the Chuchu treats that float around the level for Charlotte to grab.
#pragma once
#include "game.h"

void treats_init(void);
void treats_update(void);
void treats_draw(void);
void treats_draw_count(void);   // Call it after hud_start().
int treats_found(void);         // How many she has.
