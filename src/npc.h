// npc: Shere Khan. He sits on his crate, and you can talk to him with B.
// (NPC is short for "non-player character".)
#pragma once
#include "game.h"
#include "input.h"

extern bool npc_talking;     // True while his speech box is open.

void npc_init(void);
void npc_update(const Input *input);
void npc_draw(void);
void npc_draw_words(void);   // Call it after hud_start().
