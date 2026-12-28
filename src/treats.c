// treats.c - the Chuchu treats that float around the level.
//
// Each t in the level file is one treat.

#include "treats.h"
#include "hud.h"
#include "level.h"
#include "model.h"
#include "player.h"
#include "shadow.h"

// ---- Tuning ----
#define SIZE          1.1f   // 1 is the size it was made in Blender.
#define FLOAT_HEIGHT 36.0f   // How far above the floor it floats.
#define BOB_HEIGHT    5.0f   // How far it drifts up and down.
#define BOB_SPEED     0.05f  // In radians per frame: a full turn is 6.28.
#define SPIN_SPEED    0.04f
#define GRAB_DISTANCE 42.0f  // How near Charlotte has to be to grab it.
#define CHEST_HEIGHT 22.0f   // Measure from here, not from her paws.

#define MAX_TREATS   16

typedef struct {
  Model model;
  float middle;              // The height it bobs around.
  bool found;
} Treat;

static Treat treats[MAX_TREATS];
static int count, found;
static float bob;            // How far through a bob we are, as an angle.

void treats_init(void)
{
  count = level_treat_count();
  assertf(count <= MAX_TREATS, "Too many treats: raise MAX_TREATS in treats.c");

  for (int i = 0; i < count; i++) {
    treats[i].model = (i == 0) ? model_create("rom:/models/chuchu.t3dm", SIZE)
                               : model_copy(&treats[0].model);
    treats[i].model.position = level_treat(i);
    treats[i].middle = treats[i].model.position.y + FLOAT_HEIGHT;
  }
}

void treats_update(void)
{
  // Start again after a full turn. The numbers would get less exact if they
  // kept growing forever.
  bob = fmodf(bob + BOB_SPEED, T3D_PI * 2);

  fm_vec3_t chest = player.position;
  chest.y += CHEST_HEIGHT;

  for (int i = 0; i < count; i++) {
    if (treats[i].found) continue;

    Model *model = &treats[i].model;
    model->facing = fmodf(model->facing + SPIN_SPEED, T3D_PI * 2);
    model->position.y = treats[i].middle + fm_sinf(bob) * BOB_HEIGHT;

    if (fm_vec3_distance(&chest, &model->position) < GRAB_DISTANCE) {
      treats[i].found = true;
      found++;
    }
  }
}

void treats_draw(void)
{
  for (int i = 0; i < count; i++) {
    if (treats[i].found) continue;
    model_draw(&treats[i].model);
    shadow_draw(&treats[i].model.position, 14);
  }
}

void treats_draw_count(void)
{
  if (count > 0) hud_count("Chuchu treats", found, count);
}

int treats_found(void)
{
  return found;
}
