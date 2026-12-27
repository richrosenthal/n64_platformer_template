// model: something made in Blender, with a place in the world.
#pragma once
#include "game.h"
#include <t3d/t3dmodel.h>

typedef struct {
  rspq_block_t *drawing;   // A recording of the drawing commands.
  T3DMat4FP *matrices;     // Where it is, which way it faces, and its size.
  int frame;               // Which of the matrices to use next.
  fm_vec3_t position;
  float facing;            // Which way it faces, as an angle.
  float scale;             // 1 is the size it was made in Blender.
} Model;

Model model_create(const char *path, float scale);
Model model_copy(const Model *original);   // Another one of the same thing.
void model_draw(Model *model);
