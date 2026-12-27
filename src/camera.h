// camera: follows Charlotte around.
#pragma once
#include "game.h"
#include "input.h"

extern float camera_angle;   // Which way the camera looks.

void camera_init(void);
void camera_reset(void);     // Jump straight to behind the player.
void camera_update(const Input *input);
void camera_use(void);       // Draw from here. Call it once a frame.
