// camera.c - follows behind Charlotte. The C buttons move it around her.

#include "camera.h"
#include "player.h"

// ---- Tuning ----
#define DISTANCE     190.0f  // How far away the camera stays.
#define LOOK_ABOVE    30.0f  // Look a little above her paws.
#define FOLLOW_SPEED  0.15f  // How quickly it catches up: 1 is at once.
#define SWING_SPEED   0.012f // How quickly it swings around behind her.
#define TURN_SPEED    0.04f  // How quickly C-left and C-right turn it.
#define TILT_SPEED    0.02f  // How quickly C-up and C-down tilt it.
#define TILT_START    0.45f  // 0 is level with her, 1.57 is straight above.
#define TILT_MIN      0.15f
#define TILT_MAX      1.20f

float camera_angle;
static float tilt;
static fm_vec3_t target;     // The spot it looks at.
static T3DViewport viewport;

static fm_vec3_t wanted_target(void)
{
  fm_vec3_t spot = player.position;
  spot.y += LOOK_ABOVE;
  return spot;
}

void camera_init(void)
{
  viewport = t3d_viewport_create_buffered(FRAME_COUNT);
  camera_reset();
}

void camera_reset(void)
{
  camera_angle = player.facing;
  tilt = TILT_START;
  target = wanted_target();
}

void camera_update(const Input *input)
{
  camera_angle += input->camera_turn * TURN_SPEED;
  tilt += input->camera_tilt * TILT_SPEED;
  tilt = fmaxf(TILT_MIN, fminf(tilt, TILT_MAX));

  // While she runs, swing around to end up behind her. sin() makes the swing
  // strongest when she runs sideways, and 0 when she runs straight at us, so
  // running toward the camera doesn't spin it.
  bool running = input->stick_x != 0 || input->stick_y != 0;
  if (running && input->camera_turn == 0) {
    camera_angle += fm_sinf(player.facing - camera_angle) * SWING_SPEED;
  }

  // Move part of the way to where we want to look, for a smooth follow.
  fm_vec3_t wanted = wanted_target();
  fm_vec3_lerp(&target, &target, &wanted, FOLLOW_SPEED);
}

void camera_use(void)
{
  float flat = fm_cosf(tilt) * DISTANCE;
  fm_vec3_t position = {{
    target.x - fm_sinf(camera_angle) * flat,
    target.y + fm_sinf(tilt) * DISTANCE,
    target.z - fm_cosf(camera_angle) * flat,
  }};

  // Things nearer than 10 or farther than 1600 aren't drawn.
  t3d_viewport_set_projection(&viewport, T3D_DEG_TO_RAD(65.0f), 10.0f, 1600.0f);
  t3d_viewport_look_at(&viewport, &position, &target, &(fm_vec3_t){{0, 1, 0}});
  t3d_viewport_attach(&viewport);
}
