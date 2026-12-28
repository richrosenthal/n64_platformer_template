// main.c - startup and the game loop.
//
// Each frame: read the controller, move things, then draw them. The other
// files each look after one thing. docs/how-it-works.md is a tour.

#include "camera.h"
#include "hud.h"
#include "input.h"
#include "level.h"
#include "npc.h"
#include "player.h"
#include "shadow.h"
#include "treats.h"

#define FALL_LIMIT -250.0f   // Fall below this height and you start again.

static void start_drawing(void)
{
  rdpq_attach(display_get(), display_get_zbuf());
  t3d_frame_start();
  camera_use();

  t3d_screen_clear_color(RGBA32(110, 170, 230, 255));   // Sky blue.
  t3d_screen_clear_depth();

  // Ambient light reaches everything. The sun shines from one direction.
  uint8_t ambient_color[4] = {110, 110, 120, 255};
  uint8_t sun_color[4]     = {255, 250, 235, 255};
  fm_vec3_t sun_direction  = {{0.5f, 1.0f, 0.7f}};
  fm_vec3_norm(&sun_direction, &sun_direction);         // Make its length exactly 1.
  t3d_light_set_ambient(ambient_color);
  t3d_light_set_directional(0, sun_color, &sun_direction);
  t3d_light_set_count(1);
}

int main(void)
{
  // ---- Setup: runs once ----

  // Send debug messages and crash details to the emulator or flash cart.
  debug_init_isviewer();
  debug_init_usblog();

  dfs_init(DFS_DEFAULT_LOCATION);   // Lets us open "rom:/" files.
  joypad_init();                    // The controllers.

  // 320x240 screen, with 16-bit color.
  display_init(RESOLUTION_320x240, DEPTH_16_BPP, FRAME_COUNT, GAMMA_NONE, FILTERS_RESAMPLE);
  rdpq_init();                      // The chip that fills in pixels.
  t3d_init((T3DInitParams){});      // Tiny3D, with its default settings.

  level_load("rom:/levels/level1.lvl");
  shadow_init();
  hud_init();
  player_init();
  npc_init();
  treats_init();
  camera_init();

  // ---- Game loop: runs once per frame, forever ----
  while (1) {
    Input input = input_read();
    npc_update(&input);
    if (npc_talking) input = (Input){0};   // Charlotte stands still to listen.

    player_update(&input, camera_angle);
    if (player.position.y < FALL_LIMIT) {
      player_respawn();
      camera_reset();
    }
    camera_update(&input);
    treats_update();

    start_drawing();
    level_draw();
    npc_draw();
    treats_draw();
    player_draw();

    // Words go on last, so they're on top of everything.
    hud_start();
    treats_draw_count();
    npc_draw_words();
    rdpq_detach_show();             // Finish, and put it on the screen.
  }
}
