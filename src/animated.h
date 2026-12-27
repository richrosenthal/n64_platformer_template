// animated: a model with a skeleton, which can play clips made in Blender.
#pragma once
#include "model.h"
#include <t3d/t3danim.h>
#include <t3d/t3dskeleton.h>

#define MAX_CLIPS 8

typedef struct {
  Model model;             // Its place in the world, and how to draw it.
  T3DSkeleton shown;       // The pose we draw.
  T3DSkeleton clip_pose;   // The pose the current clip asks for.
  T3DAnim clips[MAX_CLIPS];
  int current;             // Which clip is playing.
} AnimatedModel;

// "names" are the names of the clips (Blender calls them actions).
AnimatedModel animated_create(const char *path, float scale, const char *const names[], int count);

void animated_play(AnimatedModel *animated, int clip);   // Fine to call every frame.
void animated_update(AnimatedModel *animated, float seconds);
void animated_draw(AnimatedModel *animated);
