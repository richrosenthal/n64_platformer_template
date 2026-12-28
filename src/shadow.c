// shadow.c - a dark, see-through circle on the ground under something.

#include "shadow.h"
#include "level.h"

#define EDGES    12      // How many corners the circle has.
#define MAX_SHADOWS 24   // The most shadows in one picture.
#define DARKNESS 110     // 0 is invisible, 255 is black.

static rspq_block_t *drawing;
static T3DMat4FP *matrices;   // Enough for every shadow in every frame.
static int next;              // Which of the matrices to use next.

void shadow_init(void)
{
  // A flat circle, 64 units in radius, made of a ring of corners.
  T3DVertPacked *verts = malloc_uncached(sizeof(T3DVertPacked) * EDGES / 2);
  for (int i = 0; i < EDGES; i++) {
    float angle = i * T3D_PI * 2 / EDGES;
    int16_t *pos = t3d_vertbuffer_get_pos(verts, i);
    pos[0] = fm_sinf(angle) * 64;
    pos[1] = 0;
    pos[2] = fm_cosf(angle) * 64;
    *t3d_vertbuffer_get_color(verts, i) = 0xFFFFFFFF;
  }
  matrices = malloc_uncached(sizeof(T3DMat4FP) * MAX_SHADOWS * FRAME_COUNT);

  rspq_block_begin();
  rdpq_sync_pipe();
  rdpq_set_mode_standard();
  rdpq_mode_combiner(RDPQ_COMBINER_FLAT);
  rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);    // Mix with what's behind it.
  rdpq_mode_zbuf(true, false);
  rdpq_set_prim_color(RGBA32(0, 0, 0, DARKNESS));
  t3d_state_set_drawflags(T3D_FLAG_DEPTH);
  t3d_vert_load(verts, 0, EDGES);
  for (int i = 1; i < EDGES - 1; i++) {
    t3d_tri_draw(0, i, i + 1);
  }
  t3d_tri_sync();
  drawing = rspq_block_end();
}

void shadow_draw(const fm_vec3_t *position, float radius)
{
  float floor = level_height_at(position->x, position->z);
  if (floor == NO_FLOOR || floor > position->y + 2) return;

  next = (next + 1) % (MAX_SHADOWS * FRAME_COUNT);
  float size = radius / 64;
  t3d_mat4fp_from_srt_euler(&matrices[next],
    (float[3]){size, 1, size},
    (float[3]){0, 0, 0},
    (float[3]){position->x, floor + 1, position->z});  // 1 above, so it isn't hidden.

  t3d_matrix_push(&matrices[next]);
  rspq_block_run(drawing);
  t3d_matrix_pop(1);
}
