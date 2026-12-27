/**
 * @file atlas.c
 * @brief Glyph atlas: many characters packed into one texture
 * @author Kevin Thomas
 * @date 2026
 *
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "atlas.h"

/**
 * @brief Pen movement for one glyph
 *
 * @param g glyph picture and metrics
 * @return stored advance, or the picture's width when none is stored
 */
static float advance_of(const GlyphInfo *g) {
  int width = g->offsetX + g->image.width;
  return (float)(g->advanceX > 0 ? g->advanceX : width);
}

/**
 * @brief Copy a picture into the atlas, pixel by pixel
 *
 * @param dst atlas image
 * @param src glyph picture
 * @param left atlas column of the picture's left edge
 * @param top atlas row of the picture's top edge
 * @return none
 */
static void copy_pixels(Image *dst, Image src, int left, int top) {
  for (int y = 0; y < src.height; ++y)
    for (int x = 0; x < src.width; ++x)
      ImageDrawPixel(dst, left + x, top + y, GetImageColor(src, x, y));
}

/**
 * @brief Copy one glyph picture into its place and record it
 *
 * @param a atlas
 * @param at place chosen by the packer
 * @param g glyph picture and metrics
 * @return none
 */
static void store(atlas_t *a, const packed_t *at, const GlyphInfo *g) {
  Rectangle cell = {(float)at->x, (float)at->y, (float)at->w, (float)at->h};
  Vector2 offset = {(float)g->offsetX, (float)g->offsetY};
  copy_pixels(&a->image, g->image, at->x, at->y);
  a->glyphs[at->id] = (glyph_t){cell, offset, advance_of(g)};
}

/**
 * @brief Find room for one glyph and store it
 *
 * @param a atlas
 * @param g glyph picture and metrics
 * @return false when the atlas is full
 */
static bool add_glyph(atlas_t *a, const GlyphInfo *g) {
  int id = g->value - ATLAS_FIRST;
  if (id < 0 || id >= ATLAS_GLYPHS)
    return true;
  if (!packer_add(&a->packer, id, g->image.width, g->image.height, ATLAS_GAP))
    return false;
  return store(a, &a->packer.items[a->packer.count - 1], g), true;
}

bool atlas_build(atlas_t *a, const GlyphInfo *src, int count) {
  *a = (atlas_t){.image = GenImageColor(ATLAS_SIZE, ATLAS_SIZE, BLANK)};
  packer_init(&a->packer, ATLAS_SIZE, ATLAS_SIZE);
  bool ok = true;
  for (int i = 0; i < count && ok; ++i)
    ok = add_glyph(a, &src[i]);
  return ok;
}

void atlas_upload(atlas_t *a) { a->texture = LoadTextureFromImage(a->image); }

void atlas_free(atlas_t *a) {
  if (a->texture.id != 0)
    UnloadTexture(a->texture);
  UnloadImage(a->image);
  *a = (atlas_t){0};
}

const glyph_t *atlas_glyph(const atlas_t *a, char c) {
  bool known = c >= ATLAS_FIRST && c <= ATLAS_LAST;
  return &a->glyphs[(known ? c : '?') - ATLAS_FIRST];
}

float atlas_measure(const atlas_t *a, const char *text, int len) {
  float w = 0.0f;
  for (int i = 0; i < len; ++i)
    w += atlas_glyph(a, text[i])->advance + ATLAS_GAP;
  return len > 0 ? w - ATLAS_GAP : 0.0f;
}

/**
 * @brief Draw one glyph at the pen
 *
 * @param a uploaded atlas
 * @param g glyph
 * @param pen pen position on the screen
 * @param scale screen pixels per atlas pixel
 * @param tint text color
 * @return none
 */
static void draw_glyph(const atlas_t *a, const glyph_t *g, Vector2 pen,
                       float scale, Color tint) {
  Rectangle to = {pen.x + g->offset.x * scale, pen.y + g->offset.y * scale,
                  g->cell.width * scale, g->cell.height * scale};
  DrawTexturePro(a->texture, g->cell, to, (Vector2){0, 0}, 0.0f, tint);
}

void atlas_text(const atlas_t *a, const char *text, int len, Vector2 pen,
                float scale, Color tint) {
  for (int i = 0; i < len; ++i) {
    const glyph_t *g = atlas_glyph(a, text[i]);
    draw_glyph(a, g, pen, scale, tint);
    pen.x += (g->advance + ATLAS_GAP) * scale;
  }
}
