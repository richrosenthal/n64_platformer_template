// level: loads a level file, draws it, and says how high the ground is.
#pragma once
#include "game.h"

// The "height" of a hole: so far down that you never land on it.
#define NO_FLOOR -100000.0f

void level_load(const char *path);
void level_draw(void);

// The height of whatever is solid at this spot: the floor, or a crate's lid.
float level_height_at(float x, float z);

// Where things in the level file are.
fm_vec3_t level_start(void);         // Where the player starts.
bool level_has_cat(void);            // Is Shere Khan in this level?
fm_vec3_t level_cat(void);           // The lid of the crate he sits on.
int level_treat_count(void);
fm_vec3_t level_treat(int number);   // The floor under a treat. The first is 0.
