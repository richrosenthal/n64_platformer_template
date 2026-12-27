// Charlotte the cat next to a crate, both turning slowly.
//
// How it works, in one breath: we load two models that were made in Blender,
// then loop forever. Each time round the loop we turn them a little and draw
// one frame.

#include <libdragon.h>       // The RDK: talks to the N64's screen, controllers, etc.
#include <t3d/t3d.h>         // Tiny3D: draws 3D triangles.
#include <t3d/t3dmodel.h>    // Tiny3D: loads models.

// We draw into 3 pictures in turn: one is on screen while the others are
// being drawn, so you never see a half-finished frame.
#define FRAME_COUNT 3

#define TURN_SPEED  0.01f    // How far things turn each frame, in radians.

// 1 meter in Blender becomes 64 units in the game.
#define METER 64.0f

// Everything we need to know about one thing in the world.
typedef struct {
  T3DModel *model;       // Its shape and materials.
  rspq_block_t *draw;    // A recording of the drawing commands (see below).
  T3DMat4FP *matrices;   // Where it is, which way it faces, and its size.
  float x, y, z;         // Position. +x is right, +y is up, +z is toward you.
  float scale;           // 1 is the size it was made in Blender.
} Object;

static Object create_object(const char *path, float x, float y, float z, float scale)
{
  Object object = { .x = x, .y = y, .z = z, .scale = scale };

  // "rom:/" is where the files from assets/ end up. See the Makefile.
  object.model = t3d_model_load(path);

  // Drawing a model takes many commands, and they're the same every frame. So
  // we record them once here, then just play the recording back each frame.
  rspq_block_begin();
  t3d_model_draw(object.model);
  object.draw = rspq_block_end();

  // One matrix for each frame, because the graphics chip may still be reading
  // the last one while we work out the next. "uncached" memory makes sure the
  // graphics chip always sees what the CPU wrote.
  object.matrices = malloc_uncached(sizeof(T3DMat4FP) * FRAME_COUNT);
  return object;
}

static void draw_object(Object *object, int frame, float angle)
{
  float scale[3]    = {object->scale, object->scale, object->scale};
  float rotation[3] = {0, angle, 0};
  float position[3] = {object->x, object->y, object->z};
  T3DMat4FP *matrix = &object->matrices[frame];

  t3d_mat4fp_from_srt_euler(matrix, scale, rotation, position);
  t3d_matrix_push(matrix);
  rspq_block_run(object->draw);
  t3d_matrix_pop(1);
}

int main(void)
{
  // ---- Setup: runs once ----

  // Send debug messages and crash details to the emulator or flash cart.
  debug_init_isviewer();
  debug_init_usblog();

  dfs_init(DFS_DEFAULT_LOCATION);   // Lets us open "rom:/" files.

  // 320x240 screen, with 16-bit color.
  display_init(RESOLUTION_320x240, DEPTH_16_BPP, FRAME_COUNT, GAMMA_NONE, FILTERS_RESAMPLE);
  rdpq_init();                      // The chip that fills in pixels.
  t3d_init((T3DInitParams){});      // Tiny3D, with its default settings.

  Object crate     = create_object("rom:/models/crate.t3dm",
                                   -1.1f * METER, 0, 0, 1.0f);
  Object charlotte = create_object("rom:/models/charlotte_standing.t3dm",
                                   0.7f * METER, 0, 0, 0.7f);

  T3DViewport viewport = t3d_viewport_create_buffered(FRAME_COUNT);
  const fm_vec3_t camera_pos    = {{0, 1.4f * METER, 3.2f * METER}};
  const fm_vec3_t camera_target = {{0, 0.45f * METER, 0}};
  const fm_vec3_t up            = {{0, 1, 0}};

  // Ambient light reaches everything. The sun shines from one direction.
  uint8_t ambient_color[4] = {110, 110, 120, 255};
  uint8_t sun_color[4]     = {255, 250, 235, 255};
  fm_vec3_t sun_direction  = {{0.5f, 1.0f, 1.0f}};
  fm_vec3_norm(&sun_direction, &sun_direction);  // Make its length exactly 1.

  int frame = 0;
  float angle = 0.0f;

  // ---- Game loop: runs once per frame, forever ----
  while (1) {
    // 1. Update: turn everything a little.
    frame = (frame + 1) % FRAME_COUNT;
    angle += TURN_SPEED;

    // Aim the camera. Things nearer than 10 or farther than 600 aren't drawn.
    t3d_viewport_set_projection(&viewport, T3D_DEG_TO_RAD(55.0f), 10.0f, 600.0f);
    t3d_viewport_look_at(&viewport, &camera_pos, &camera_target, &up);

    // 2. Draw: start a new frame and clear it to sky blue.
    rdpq_attach(display_get(), display_get_zbuf());
    t3d_frame_start();
    t3d_viewport_attach(&viewport);
    t3d_screen_clear_color(RGBA32(90, 140, 200, 255));
    t3d_screen_clear_depth();

    t3d_light_set_ambient(ambient_color);
    t3d_light_set_directional(0, sun_color, &sun_direction);
    t3d_light_set_count(1);

    draw_object(&crate, frame, angle);
    draw_object(&charlotte, frame, angle);

    // 3. Finish the frame and put it on the screen.
    rdpq_detach_show();
  }
}
