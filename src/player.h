// player: Charlotte. How she runs, jumps, lands and looks.
#pragma once
#include "game.h"
#include "input.h"

typedef struct {
  fm_vec3_t position;      // The spot on the ground between her paws.
  fm_vec3_t speed;         // How far she moves each frame.
  float facing;            // Which way she faces, as an angle.
  bool on_ground;
} Player;

extern Player player;

void player_init(void);
void player_respawn(void);
void player_update(const Input *input, float camera_angle);
void player_draw(void);
