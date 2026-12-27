// collision: stops things from going through walls and floors.
#pragma once
#include "game.h"

// Moves something sideways, stopping at walls. "radius" is half its width.
// If it hits a wall, its speed in that direction becomes 0.
void collision_move(fm_vec3_t *position, fm_vec3_t *speed, float radius);

// The height of the ground under something this wide.
float collision_floor(const fm_vec3_t *position, float radius);
