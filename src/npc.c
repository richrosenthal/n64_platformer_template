// npc.c - Shere Khan. He sits on his crate, and you can talk to him with B.

#include "npc.h"
#include "animated.h"
#include "hud.h"
#include "level.h"
#include "player.h"
#include "treats.h"

// ---- Tuning ----
#define TALK_DISTANCE 130.0f // How near Charlotte has to be. A square is 64.
#define SIZE          0.45f  // The same as Charlotte's.
#define SIT_FORWARD   5.0f   // Sit a little forward, so his tail fits the crate.

// His only clip. It's a copy of Charlotte's, so they move the same way.
static const char *const clip_names[] = {"Idle"};

bool npc_talking;
static AnimatedModel shere_khan;
static bool near;            // Is Charlotte close enough to talk?
static bool asked;           // Has he told her about the treats yet?

void npc_init(void)
{
  if (!level_has_cat()) return;

  shere_khan = animated_create("rom:/models/shere_khan_animated.t3dm", SIZE, clip_names, 1);
  shere_khan.model.position = level_cat();
  shere_khan.model.position.z += SIT_FORWARD;
}

static bool charlotte_is_near(void)
{
  // Only how far away she is along the ground, because he's up on a crate.
  float x = player.position.x - shere_khan.model.position.x;
  float z = player.position.z - shere_khan.model.position.z;
  return player.on_ground && x * x + z * z < TALK_DISTANCE * TALK_DISTANCE;
}

void npc_update(const Input *input)
{
  if (!level_has_cat()) return;

  // B opens the speech box, and B closes it again.
  near = charlotte_is_near();
  if (input->talk_pressed) {
    if (npc_talking) {
      npc_talking = false;
      asked = true;
    } else if (near) {
      npc_talking = true;
    }
  }
  animated_update(&shere_khan, 1 / 60.0f);
}

void npc_draw(void)
{
  if (level_has_cat()) animated_draw(&shere_khan);
}

void npc_draw_words(void)
{
  if (!level_has_cat()) return;

  int found = treats_found(), total = level_treat_count();

  if (!npc_talking) {
    if (near) hud_prompt("B: Talk");
  } else if (found == total) {
    hud_speech("Shere Khan", "You found all %d Chuchu treats! Thank you, Charlotte!", total);
  } else if (found == 0 || !asked) {
    hud_speech("Shere Khan", "Hey, Charlotte! My %d Chuchu treats are scattered around the map. "
                             "Can you collect them for me?", total);
  } else {
    hud_speech("Shere Khan", "You have %d of my %d Chuchu treats. Keep looking!", found, total);
  }
}
