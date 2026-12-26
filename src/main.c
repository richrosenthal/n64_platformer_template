// A spinning cube: the smallest useful 3D program for the N64.
//
// How it works, in one breath: we describe a cube once, then loop forever.
// Each time round the loop we turn the cube a little and draw one frame.

#include <libdragon.h>   // The RDK: talks to the N64's screen, controllers, etc.
#include <t3d/t3d.h>     // Tiny3D: draws 3D triangles.

// A cube has 6 faces, and we give every face its own 4 corners.
// (Faces can't share corners here, because each face has its own color.)
#define FACE_COUNT  6
#define VERT_COUNT  (FACE_COUNT * 4)

#define CUBE_SIZE   16      // Distance from the cube's middle to each face.
#define SPIN_SPEED  0.03f   // How far the cube turns each frame, in radians.

// The 4 corners of each face, as x, y, z. +x is right, +y is up.
// Corners go counter-clockwise when you look at the face from outside.
static const int8_t face_corners[FACE_COUNT][4][3] = {
  {{-1,-1, 1}, { 1,-1, 1}, { 1, 1, 1}, {-1, 1, 1}},  // front  (+z)
  {{ 1,-1,-1}, {-1,-1,-1}, {-1, 1,-1}, { 1, 1,-1}},  // back   (-z)
  {{ 1,-1, 1}, { 1,-1,-1}, { 1, 1,-1}, { 1, 1, 1}},  // right  (+x)
  {{-1,-1,-1}, {-1,-1, 1}, {-1, 1, 1}, {-1, 1,-1}},  // left   (-x)
  {{-1, 1, 1}, { 1, 1, 1}, { 1, 1,-1}, {-1, 1,-1}},  // top    (+y)
  {{-1,-1,-1}, { 1,-1,-1}, { 1,-1, 1}, {-1,-1, 1}},  // bottom (-y)
};

// Which way each face points. The light uses this to decide how bright it is.
static const fm_vec3_t face_normals[FACE_COUNT] = {
  {{0,0,1}}, {{0,0,-1}}, {{1,0,0}}, {{-1,0,0}}, {{0,1,0}}, {{0,-1,0}},
};

// One color per face, written as 0xRRGGBBAA (red, green, blue, alpha).
static const uint32_t face_colors[FACE_COUNT] = {
  0xFF4040FF,  // front:  red
  0xFF9020FF,  // back:   orange
  0x40D040FF,  // right:  green
  0x4080FFFF,  // left:   blue
  0xFFE040FF,  // top:    yellow
  0xC050FFFF,  // bottom: purple
};

// Copies the tables above into the layout Tiny3D wants.
static T3DVertPacked *create_cube(void)
{
  // Tiny3D stores vertices in pairs ("A" and "B"), so we need half as many.
  // The graphics chip reads this memory directly, without seeing the CPU's
  // cache. "uncached" memory makes sure it always sees what we wrote.
  T3DVertPacked *verts = malloc_uncached(sizeof(T3DVertPacked) * VERT_COUNT / 2);

  for (int face = 0; face < FACE_COUNT; face++) {
    uint16_t normal = t3d_vert_pack_normal(&face_normals[face]);

    for (int pair = 0; pair < 2; pair++) {
      const int8_t *a = face_corners[face][pair * 2];
      const int8_t *b = face_corners[face][pair * 2 + 1];

      verts[face * 2 + pair] = (T3DVertPacked){
        .posA  = {a[0] * CUBE_SIZE, a[1] * CUBE_SIZE, a[2] * CUBE_SIZE},
        .rgbaA = face_colors[face],
        .normA = normal,
        .posB  = {b[0] * CUBE_SIZE, b[1] * CUBE_SIZE, b[2] * CUBE_SIZE},
        .rgbaB = face_colors[face],
        .normB = normal,
      };
    }
  }
  return verts;
}

int main(void)
{
  // ---- Setup: runs once ----

  // Send debug messages and crash details to the emulator or flash cart.
  debug_init_isviewer();
  debug_init_usblog();

  // 320x240 screen, 16-bit color, and 3 frame buffers: one being shown
  // while the others are drawn, so you never see a half-finished frame.
  display_init(RESOLUTION_320x240, DEPTH_16_BPP, 3, GAMMA_NONE, FILTERS_RESAMPLE);
  rdpq_init();                   // The chip that fills in pixels.
  t3d_init((T3DInitParams){});   // Tiny3D, with its default settings.

  T3DVertPacked *cube = create_cube();
  T3DViewport viewport = t3d_viewport_create();

  // A matrix says where an object is, how it is turned, and its size.
  // We need one for each frame buffer, because the graphics chip may still
  // be reading last frame's matrix while we work out the next one.
  T3DMat4FP *cube_matrices = malloc_uncached(sizeof(T3DMat4FP) * 3);
  int frame = 0;

  const fm_vec3_t camera_pos    = {{0, 30, 70}};
  const fm_vec3_t camera_target = {{0, 0, 0}};
  const fm_vec3_t up            = {{0, 1, 0}};

  // Ambient light reaches everything. The sun shines from one direction.
  uint8_t ambient_color[4] = {80, 80, 80, 255};
  uint8_t sun_color[4]     = {255, 255, 255, 255};
  fm_vec3_t sun_direction  = {{0.5f, 1.0f, 1.0f}};
  fm_vec3_norm(&sun_direction, &sun_direction);  // Make its length exactly 1.

  float angle = 0.0f;

  // ---- Game loop: runs once per frame, forever ----
  while (1) {
    // 1. Update: turn the cube a little.
    angle += SPIN_SPEED;
    frame = (frame + 1) % 3;

    float scale[3]    = {1, 1, 1};
    float rotation[3] = {angle * 0.5f, angle, 0};
    float position[3] = {0, 0, 0};
    t3d_mat4fp_from_srt_euler(&cube_matrices[frame], scale, rotation, position);

    // Aim the camera. Things nearer than 10 or farther than 200 aren't drawn.
    t3d_viewport_set_projection(&viewport, T3D_DEG_TO_RAD(60.0f), 10.0f, 200.0f);
    t3d_viewport_look_at(&viewport, &camera_pos, &camera_target, &up);

    // 2. Draw: start a new frame and clear it to dark blue.
    rdpq_attach(display_get(), display_get_zbuf());
    t3d_frame_start();
    t3d_viewport_attach(&viewport);
    t3d_screen_clear_color(RGBA32(20, 24, 60, 255));
    t3d_screen_clear_depth();

    t3d_light_set_ambient(ambient_color);
    t3d_light_set_directional(0, sun_color, &sun_direction);
    t3d_light_set_count(1);

    // Use plain shaded colors (no textures), hide whatever is behind
    // something else (DEPTH), and skip faces pointing away (CULL_BACK).
    rdpq_mode_combiner(RDPQ_COMBINER_SHADE);
    t3d_state_set_drawflags(T3D_FLAG_SHADED | T3D_FLAG_DEPTH | T3D_FLAG_CULL_BACK);

    // Load the corners, placed using the cube's matrix.
    t3d_matrix_push(&cube_matrices[frame]);
    t3d_vert_load(cube, 0, VERT_COUNT);
    t3d_matrix_pop(1);

    // The N64 only draws triangles, so each square face is two of them.
    for (int face = 0; face < FACE_COUNT; face++) {
      int v = face * 4;
      t3d_tri_draw(v, v + 1, v + 2);
      t3d_tri_draw(v + 2, v + 3, v);
    }
    t3d_tri_sync();  // Wait until all triangles have been sent.

    // 3. Finish the frame and put it on the screen.
    rdpq_detach_show();
  }
}
