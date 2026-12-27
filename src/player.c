// player.c - Charlotte. How she runs, jumps, lands and looks.

#include "player.h"
#include "animated.h"
#include "collision.h"
#include "level.h"
#include "shadow.h"

// ---- Tuning: tweak these to change how the game feels ----
// Speeds are in units per frame. A square is 64 units and a block is 32.
#define RUN_SPEED     4.0f   // Top speed, with the stick pushed all the way.
#define ACCELERATION  0.35f  // Added to her speed each frame.
#define FRICTION      0.45f  // Taken off each frame when you let go.
#define TURN_SPEED    0.25f  // How quickly she turns: 0 is never, 1 is at once.

#define JUMP_SPEED    7.5f   // Upward speed at the start of a jump.
#define GRAVITY       0.60f  // Normal gravity.
#define GRAVITY_HOLD  0.26f  // Lighter while rising with A held = higher jump.
#define MAX_FALL     10.0f

#define RADIUS       22.0f   // Half her width, for bumping into things.
#define SIZE          0.45f  // 1 is the size she was made in Blender.

#define RUN_CLIP_SPEED 1.0f  // How fast her legs go at top speed.

// Her clips. The names must match the actions in charlotte_animated.blend.
enum { IDLE, RUN, JUMP, CLIP_COUNT };
static const char *const clip_names[CLIP_COUNT] = {"Idle", "Run", "Jump"};

Player player;
static AnimatedModel charlotte;

void player_init(void)
{
  charlotte = animated_create("rom:/models/charlotte_animated.t3dm", SIZE, clip_names, CLIP_COUNT);
  t3d_anim_set_looping(&charlotte.clips[JUMP], false);   // Hold the last pose.
  player_respawn();
}

void player_respawn(void)
{
  player = (Player){
    .position = level_start(),
    .facing = T3D_PI,          // Away from the camera, into the level.
    .on_ground = true,
  };
}

// ---------------------------------------------------------------------------
// run: speed up toward where the stick points, or slow down with friction.
static void run(const Input *input, float camera_angle)
{
  // The stick is relative to the camera: up means "away from the camera".
  float forward_x = fm_sinf(camera_angle), forward_z = fm_cosf(camera_angle);
  float right_x = -forward_z, right_z = forward_x;

  float wanted_x = (forward_x * input->stick_y + right_x * input->stick_x) * RUN_SPEED;
  float wanted_z = (forward_z * input->stick_y + right_z * input->stick_x) * RUN_SPEED;
  bool stick_used = wanted_x != 0 || wanted_z != 0;

  // Change our speed a little at a time until it's the speed we want.
  float change_x = wanted_x - player.speed.x;
  float change_z = wanted_z - player.speed.z;
  float change = sqrtf(change_x * change_x + change_z * change_z);
  float most = stick_used ? ACCELERATION : FRICTION;
  if (change > most) {
    change_x *= most / change;
    change_z *= most / change;
  }
  player.speed.x += change_x;
  player.speed.z += change_z;

  if (stick_used) {
    float wanted_facing = fm_atan2f(wanted_x, wanted_z);
    player.facing = t3d_lerp_angle(player.facing, wanted_facing, TURN_SPEED);
  }
}

// ---------------------------------------------------------------------------
// jump_and_fall: start a jump, then let gravity pull her back down.
static void jump_and_fall(const Input *input)
{
  if (input->jump_pressed && player.on_ground) {
    player.speed.y = JUMP_SPEED;
    player.on_ground = false;
  }

  bool rising = player.speed.y > 0;
  player.speed.y -= (rising && input->jump_held) ? GRAVITY_HOLD : GRAVITY;
  if (player.speed.y < -MAX_FALL) player.speed.y = -MAX_FALL;
  player.position.y += player.speed.y;

  // Land when her feet reach the ground.
  float floor = collision_floor(&player.position, RADIUS);
  player.on_ground = player.speed.y <= 0 && player.position.y <= floor;
  if (player.on_ground) {
    player.position.y = floor;
    player.speed.y = 0;
  }
}

// ---------------------------------------------------------------------------
// animate: pick the clip that matches what she's doing.
static void animate(void)
{
  float speed = sqrtf(player.speed.x * player.speed.x + player.speed.z * player.speed.z);

  if (!player.on_ground) {
    animated_play(&charlotte, JUMP);
  } else if (speed > 0.3f) {
    animated_play(&charlotte, RUN);
    // Slower running means slower legs, but never slower than 0.3.
    t3d_anim_set_speed(&charlotte.clips[RUN], fmaxf(speed / RUN_SPEED, 0.3f) * RUN_CLIP_SPEED);
  } else {
    animated_play(&charlotte, IDLE);
  }
  animated_update(&charlotte, 1 / 60.0f);
}

void player_update(const Input *input, float camera_angle)
{
  run(input, camera_angle);
  collision_move(&player.position, &player.speed, RADIUS);
  jump_and_fall(input);
  animate();
}

void player_draw(void)
{
  charlotte.model.position = player.position;
  charlotte.model.facing = player.facing;
  animated_draw(&charlotte);
  shadow_draw(&player.position, RADIUS);
}
