// input: what the player is asking for, read from the controller.
#pragma once
#include "game.h"

typedef struct {
  float stick_x, stick_y;  // -1 to 1. +x is right, +y is up (away from you).
  bool jump_pressed;       // A went down this frame.
  bool jump_held;          // A is down.
  bool talk_pressed;       // B went down this frame.
  float camera_turn;       // -1 (C-left), 0 or 1 (C-right).
  float camera_tilt;       // -1 (C-down), 0 or 1 (C-up).
} Input;

Input input_read(void);
