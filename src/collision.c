// collision.c - stops things from going through walls and floors.
//
// We treat everything that moves as a box, and look at the level under the
// box's 4 corners. A corner over ground that's higher than our feet is inside
// a wall.

#include "collision.h"
#include "level.h"

// Ground this much higher than our feet still counts as floor, not wall. It
// only has to cover tiny rounding errors.
#define STEP_UP 2.0f

float collision_floor(const fm_vec3_t *position, float radius)
{
  float highest = NO_FLOOR;
  for (int side_x = -1; side_x <= 1; side_x += 2) {
    for (int side_z = -1; side_z <= 1; side_z += 2) {
      highest = fmaxf(highest, level_height_at(position->x + side_x * radius,
                                               position->z + side_z * radius));
    }
  }
  return highest;
}

// Moves along one axis (0 is x, 2 is z).
static void move_axis(fm_vec3_t *position, fm_vec3_t *speed, float radius, int axis)
{
  if (speed->v[axis] == 0) return;
  position->v[axis] += speed->v[axis];

  if (collision_floor(position, radius) <= position->y + STEP_UP) return;

  // We're in a wall. Walls are always on the edge of a square, so find that
  // edge and stand just outside it.
  const float GAP = 0.1f;
  if (speed->v[axis] > 0) {
    float edge = floorf((position->v[axis] + radius) / SQUARE_SIZE) * SQUARE_SIZE;
    position->v[axis] = edge - radius - GAP;
  } else {
    float edge = ceilf((position->v[axis] - radius) / SQUARE_SIZE) * SQUARE_SIZE;
    position->v[axis] = edge + radius + GAP;
  }
  speed->v[axis] = 0;
}

void collision_move(fm_vec3_t *position, fm_vec3_t *speed, float radius)
{
  // One axis at a time, so you slide along a wall instead of sticking to it.
  move_axis(position, speed, radius, 0);
  move_axis(position, speed, radius, 2);
}
