// shadow: a dark spot on the ground, so you can see where a jump will land.
#pragma once
#include "game.h"

void shadow_init(void);
void shadow_draw(const fm_vec3_t *position, float radius);
