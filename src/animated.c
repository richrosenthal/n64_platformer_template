// animated.c - loads, plays and draws models that have a skeleton.

#include "animated.h"

// How quickly one clip melts into the next: 1 is at once. Lower is smoother,
// but too low makes every movement look lazy.
#define BLEND_SPEED 0.4f

AnimatedModel animated_create(const char *path, float scale, const char *const names[], int count)
{
  assertf(count <= MAX_CLIPS, "Too many clips: raise MAX_CLIPS in animated.h");

  T3DModel *shape = t3d_model_load(path);
  AnimatedModel animated = {
    .shown = t3d_skeleton_create_buffered(shape, FRAME_COUNT),
  };
  animated.clip_pose = t3d_skeleton_clone(&animated.shown, false);

  for (int i = 0; i < count; i++) {
    animated.clips[i] = t3d_anim_create(shape, names[i]);
    t3d_anim_attach(&animated.clips[i], &animated.clip_pose);
  }

  // Record the drawing commands, like model.c does, but for a skeleton.
  Model model = { .scale = scale };
  rspq_block_begin();
  t3d_model_draw_skinned(shape, &animated.shown);
  model.drawing = rspq_block_end();
  animated.model = model_copy(&model);

  return animated;
}

void animated_play(AnimatedModel *animated, int clip)
{
  if (clip == animated->current) return;
  animated->current = clip;

  // A clip only moves the bones it uses. Put them all back first, so none are
  // left where the last clip put them.
  t3d_skeleton_reset(&animated->clip_pose);

  t3d_anim_set_time(&animated->clips[clip], 0);      // Start from the beginning.
  t3d_anim_set_playing(&animated->clips[clip], true);
}

void animated_update(AnimatedModel *animated, float seconds)
{
  // Ask the clip for its pose, then move the pose we show part of the way
  // there. That way clips melt into each other instead of snapping.
  t3d_anim_update(&animated->clips[animated->current], seconds);
  t3d_skeleton_blend(&animated->shown, &animated->shown, &animated->clip_pose, BLEND_SPEED);
  t3d_skeleton_update(&animated->shown);
}

void animated_draw(AnimatedModel *animated)
{
  t3d_skeleton_use(&animated->shown);
  model_draw(&animated->model);
}
