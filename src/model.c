// model.c - loads and draws models made in Blender.

#include "model.h"

Model model_create(const char *path, float scale)
{
  Model model = { .scale = scale };

  // Drawing a model takes many commands, and they're the same every frame. So
  // we record them once here, then just play the recording back each frame.
  T3DModel *shape = t3d_model_load(path);
  rspq_block_begin();
  t3d_model_draw(shape);
  model.drawing = rspq_block_end();

  return model_copy(&model);
}

Model model_copy(const Model *original)
{
  Model model = *original;   // Same shape, so it can share the recording.

  // One matrix for each frame, because the graphics chip may still be reading
  // the last one while we work out the next. "uncached" memory makes sure the
  // graphics chip always sees what the CPU wrote.
  model.matrices = malloc_uncached(sizeof(T3DMat4FP) * FRAME_COUNT);
  return model;
}

void model_draw(Model *model)
{
  model->frame = (model->frame + 1) % FRAME_COUNT;
  T3DMat4FP *matrix = &model->matrices[model->frame];

  float scale[3]    = {model->scale, model->scale, model->scale};
  float rotation[3] = {0, -model->facing, 0};
  t3d_mat4fp_from_srt_euler(matrix, scale, rotation, model->position.v);

  t3d_matrix_push(matrix);
  rspq_block_run(model->drawing);
  t3d_matrix_pop(1);
}
