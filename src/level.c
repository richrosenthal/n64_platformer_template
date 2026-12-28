// level.c - loads a level file, draws it, and says how high the ground is.
//
// tools/level2bin.py turns the text grid in assets/levels/ into the file we
// load here. Its top comment lists every byte.

#include "level.h"
#include "model.h"

#define CRATE_BLOCKS   2     // A crate is this many blocks tall.
#define CAT_BLOCKS     2     // And so is Shere Khan, sitting down.
#define ISLAND_BOTTOM -2     // Cliffs next to a hole go down to here, in blocks.
#define MAX_QUADS   2048     // The most flat pieces a level can be built from.
#define MAX_CRATES    32
#define LONGEST_QUAD   8     // How many equal squares we join into one piece.

// Our pictures are 32 pixels wide. Tiny3D counts in 1/32 of a pixel.
#define PICTURE_SIZE (32 * 32)

// The start of a .lvl file.
typedef struct {
  char name[4];              // "LVL2"
  uint8_t width, depth;      // In squares.
  uint8_t start_x, start_z;
  uint8_t cat_x, cat_z;      // Shere Khan. 255 means he isn't in this level.
  uint8_t crate_count;
  uint8_t treat_count;
  uint8_t heights[];         // width x depth numbers, then crates, then treats.
} LevelFile;

static LevelFile *level;
static uint8_t *solid;       // Like level->heights, but with crates and Shere Khan added on.

static T3DVertPacked *verts; // 4 corners for each quad, stored 2 at a time.
static int quad_count;
static rspq_block_t *drawing;
static T3DMat4FP *matrix;    // The level never moves, so it only needs one.

static Model crate_models[MAX_CRATES];

// ---- Asking about the level ----

// Floor height of a square, in blocks. Outside the level counts as a hole.
static int blocks_at(const uint8_t *grid, int x, int z)
{
  if (x < 0 || z < 0 || x >= level->width || z >= level->depth) return 0;
  return grid[z * level->width + x];
}

float level_height_at(float x, float z)
{
  int blocks = blocks_at(solid, (int)floorf(x / SQUARE_SIZE), (int)floorf(z / SQUARE_SIZE));
  return blocks == 0 ? NO_FLOOR : blocks * BLOCK_HEIGHT;
}

// The middle of a square, standing on its floor.
static fm_vec3_t square_middle(int x, int z)
{
  return (fm_vec3_t){{
    (x + 0.5f) * SQUARE_SIZE,
    blocks_at(level->heights, x, z) * BLOCK_HEIGHT,
    (z + 0.5f) * SQUARE_SIZE,
  }};
}

fm_vec3_t level_start(void)
{
  return square_middle(level->start_x, level->start_z);
}

bool level_has_cat(void)
{
  return level->cat_x != 255;
}

fm_vec3_t level_cat(void)
{
  fm_vec3_t spot = square_middle(level->cat_x, level->cat_z);
  spot.y += CRATE_BLOCKS * BLOCK_HEIGHT;
  return spot;
}

int level_treat_count(void)
{
  return level->treat_count;
}

fm_vec3_t level_treat(int number)
{
  // The treats come after the heights and the crates. Each is 2 bytes: x, z.
  const uint8_t *treats = level->heights + level->width * level->depth + level->crate_count * 2;
  return square_middle(treats[number * 2], treats[number * 2 + 1]);
}

// ---- Building the shape of the level ----

// Adds a flat rectangle. It starts at one corner, and "across" and "up" are its
// two sides. Its picture repeats once for every square of size.
static void add_quad(fm_vec3_t corner, fm_vec3_t across, fm_vec3_t up, fm_vec3_t normal)
{
  assertf(quad_count < MAX_QUADS, "This level is too big: raise MAX_QUADS in level.c");

  uint16_t packed_normal = t3d_vert_pack_normal(&normal);

  // Go around the corners: start, across, across + up, up.
  const float go_across[4] = {0, 1, 1, 0};
  const float go_up[4]     = {0, 0, 1, 1};

  for (int i = 0; i < 4; i++) {
    int v = quad_count * 4 + i;
    int16_t *pos = t3d_vertbuffer_get_pos(verts, v);
    for (int axis = 0; axis < 3; axis++) {
      pos[axis] = corner.v[axis] + across.v[axis] * go_across[i] + up.v[axis] * go_up[i];
    }

    // Which spot of the picture goes on this corner.
    int16_t *uv = t3d_vertbuffer_get_uv(verts, v);
    uv[0] = go_across[i]     * fm_vec3_len(&across) / SQUARE_SIZE * PICTURE_SIZE;
    uv[1] = (1 - go_up[i])   * fm_vec3_len(&up)     / SQUARE_SIZE * PICTURE_SIZE;

    *t3d_vertbuffer_get_color(verts, v) = 0xFFFFFFFF;  // White: don't tint it.
    *t3d_vertbuffer_get_norm(verts, v)  = packed_normal;
  }
  quad_count++;
}

static void add_tops(void)
{
  for (int z = 0; z < level->depth; z++) {
    for (int x = 0; x < level->width; ) {
      int height = blocks_at(level->heights, x, z);

      // Join neighbors of the same height into one long piece. Fewer, bigger
      // pieces are quicker to draw.
      int length = 1;
      while (length < LONGEST_QUAD && x + length < level->width &&
             blocks_at(level->heights, x + length, z) == height) length++;

      if (height > 0) {
        add_quad((fm_vec3_t){{x * SQUARE_SIZE, height * BLOCK_HEIGHT, (z + 1) * SQUARE_SIZE}},
                 (fm_vec3_t){{length * SQUARE_SIZE, 0, 0}},
                 (fm_vec3_t){{0, 0, -SQUARE_SIZE}},
                 (fm_vec3_t){{0, 1, 0}});
      }
      x += length;
    }
  }
}

// Adds a wall wherever a square is higher than its neighbor.
static void add_sides(void)
{
  // The 4 neighbors, and the wall's lower left corner seen from outside.
  static const struct { int dx, dz, corner_x, corner_z; } sides[4] = {
    { 0,  1, 0, 1},  // front  (+z)
    { 0, -1, 1, 0},  // back   (-z)
    { 1,  0, 1, 1},  // right  (+x)
    {-1,  0, 0, 0},  // left   (-x)
  };

  for (int z = 0; z < level->depth; z++) {
    for (int x = 0; x < level->width; x++) {
      int top = blocks_at(level->heights, x, z);
      if (top == 0) continue;

      for (int i = 0; i < 4; i++) {
        int dx = sides[i].dx, dz = sides[i].dz;
        int bottom = blocks_at(level->heights, x + dx, z + dz);
        if (bottom >= top) continue;
        if (bottom == 0) bottom = ISLAND_BOTTOM;

        add_quad((fm_vec3_t){{(x + sides[i].corner_x) * SQUARE_SIZE,
                              bottom * BLOCK_HEIGHT,
                              (z + sides[i].corner_z) * SQUARE_SIZE}},
                 (fm_vec3_t){{dz * SQUARE_SIZE, 0, -dx * SQUARE_SIZE}},
                 (fm_vec3_t){{0, (top - bottom) * BLOCK_HEIGHT, 0}},
                 (fm_vec3_t){{dx, 0, dz}});
      }
    }
  }
}

// ---- Drawing ----

static void draw_quads(const char *picture, int first, int end)
{
  // Put the picture in texture memory, and repeat it in both directions.
  sprite_t *sprite = sprite_load(picture);
  rdpq_sync_pipe();
  rdpq_sync_tile();
  rdpq_sync_load();
  rdpq_sprite_upload(TILE0, sprite, &(rdpq_texparms_t){
    .s.repeats = REPEAT_INFINITE, .t.repeats = REPEAT_INFINITE,
  });

  // Tiny3D holds up to 70 corners at a time, so draw 16 quads (64 corners),
  // then load the next 16.
  for (int quad = first; quad < end; quad += 16) {
    int count = end - quad;
    if (count > 16) count = 16;

    t3d_vert_load(&verts[quad * 2], 0, count * 4);
    for (int i = 0; i < count; i++) {
      int v = i * 4;
      t3d_tri_draw(v, v + 1, v + 2);
      t3d_tri_draw(v + 2, v + 3, v);
    }
    t3d_tri_sync();
  }
}

void level_load(const char *path)
{
  int size;
  level = asset_load(path, &size);
  assertf(memcmp(level->name, "LVL2", 4) == 0, "%s isn't a level file", path);
  assertf(level->crate_count <= MAX_CRATES, "Too many crates: raise MAX_CRATES in level.c");

  // Each crate makes its square taller, so you can stand on it, and can't
  // walk through it.
  int squares = level->width * level->depth;
  const uint8_t *crates = level->heights + squares;
  solid = malloc(squares);
  memcpy(solid, level->heights, squares);
  for (int i = 0; i < level->crate_count; i++) {
    int x = crates[i * 2], z = crates[i * 2 + 1];
    solid[z * level->width + x] += CRATE_BLOCKS;
    crate_models[i] = (i == 0) ? model_create("rom:/models/crate.t3dm", 1.0f)
                               : model_copy(&crate_models[0]);
    crate_models[i].position = square_middle(x, z);
  }

  // Shere Khan is solid too, so you can't jump onto his crate and into him.
  if (level_has_cat()) {
    solid[level->cat_z * level->width + level->cat_x] += CAT_BLOCKS;
  }

  // The graphics chip reads the corners directly, so they need "uncached"
  // memory: that way it always sees what the CPU wrote.
  verts = malloc_uncached(sizeof(T3DVertPacked) * 2 * MAX_QUADS);
  add_tops();
  int first_side = quad_count;
  add_sides();
  debugf("Level: %d x %d squares, %d triangles\n", level->width, level->depth, quad_count * 2);

  matrix = malloc_uncached(sizeof(T3DMat4FP));
  t3d_mat4fp_identity(matrix);

  // Record the drawing commands once, then play them back each frame.
  rspq_block_begin();
  t3d_matrix_push(matrix);
  rdpq_set_mode_standard();
  rdpq_mode_combiner(RDPQ_COMBINER_TEX_SHADE);
  rdpq_mode_zbuf(true, true);
  rdpq_mode_antialias(AA_STANDARD);
  rdpq_mode_persp(true);
  rdpq_mode_filter(FILTER_BILINEAR);
  t3d_state_set_drawflags(T3D_FLAG_TEXTURED | T3D_FLAG_SHADED | T3D_FLAG_DEPTH | T3D_FLAG_CULL_BACK);
  draw_quads("rom:/textures/grass.sprite", 0, first_side);
  draw_quads("rom:/textures/dirt.sprite", first_side, quad_count);
  t3d_matrix_pop(1);
  drawing = rspq_block_end();
}

void level_draw(void)
{
  rspq_block_run(drawing);
  for (int i = 0; i < level->crate_count; i++) {
    model_draw(&crate_models[i]);
  }
}
