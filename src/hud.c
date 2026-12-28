// hud.c - words drawn flat on the screen, on top of the 3D world.
//
// Here x and y are pixels. 0, 0 is the top left, and the screen is 320 x 240.
// Old TVs hide the edges of the picture, so stay about 16 pixels away from them.

#include "hud.h"
#include <stdarg.h>

#define FONT 1               // Our number for the font. 0 isn't allowed.

// Colors, by number.
enum { WHITE, ORANGE };

void hud_init(void)
{
  // This font comes with the RDK, so there's no file to add.
  rdpq_font_t *font = rdpq_font_load_builtin(FONT_BUILTIN_DEBUG_VAR);
  color_t black = RGBA32(0, 0, 0, 255);
  rdpq_font_style(font, WHITE,  &(rdpq_fontstyle_t){RGBA32(255, 255, 255, 255), black});
  rdpq_font_style(font, ORANGE, &(rdpq_fontstyle_t){RGBA32(255, 180, 70, 255), black});
  rdpq_text_register_font(FONT, font);
}

void hud_start(void)
{
  // Wait for the 3D drawing to finish before we change how pixels are drawn.
  rdpq_sync_pipe();
  rdpq_sync_tile();
}

// A dark box you can see through a little.
static void draw_box(int left, int top, int right, int bottom)
{
  rdpq_set_mode_standard();
  rdpq_mode_combiner(RDPQ_COMBINER_FLAT);
  rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);    // Mix with what's behind it.
  rdpq_set_prim_color(RGBA32(20, 20, 40, 200));
  rdpq_fill_rectangle(left, top, right, bottom);
}

void hud_count(const char *name, int found, int total)
{
  rdpq_text_printf(&(rdpq_textparms_t){.style_id = WHITE}, FONT, 20, 28,
                   "%s: %d/%d", name, found, total);
}

void hud_prompt(const char *words)
{
  draw_box(120, 196, 200, 216);
  rdpq_text_printf(&(rdpq_textparms_t){.style_id = WHITE, .width = 80, .align = ALIGN_CENTER},
                   FONT, 120, 210, "%s", words);
}

void hud_speech(const char *speaker, const char *words, ...)
{
  char text[256];
  va_list numbers;
  va_start(numbers, words);
  vsnprintf(text, sizeof(text), words, numbers);
  va_end(numbers);

  draw_box(20, 156, 300, 224);
  rdpq_text_printf(&(rdpq_textparms_t){.style_id = ORANGE}, FONT, 30, 172, "%s", speaker);
  rdpq_text_printf(&(rdpq_textparms_t){.style_id = WHITE, .width = 260, .wrap = WRAP_WORD},
                   FONT, 30, 186, "%s", text);
  rdpq_text_printf(&(rdpq_textparms_t){.style_id = ORANGE, .width = 260, .align = ALIGN_RIGHT},
                   FONT, 30, 218, "B: Close");
}
