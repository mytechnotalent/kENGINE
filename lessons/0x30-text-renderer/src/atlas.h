/**
 * @file atlas.h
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

#ifndef ATLAS_H
#define ATLAS_H

#include "packer.h"
#include "raylib.h"
#include <stdbool.h>

// Atlas width and height in pixels.
#define ATLAS_SIZE 128
// First and last character stored: space to tilde.
#define ATLAS_FIRST 32
#define ATLAS_LAST 126
// Number of characters stored.
#define ATLAS_GLYPHS (ATLAS_LAST - ATLAS_FIRST + 1)
// Empty pixels between glyphs, in the atlas and on a line of text.
#define ATLAS_GAP 1

/**
 * @brief Where one character lives and how to place it
 */
typedef struct {
  Rectangle cell; // Pixels of the glyph inside the atlas.
  Vector2 offset; // From the pen to the top-left corner.
  float advance;  // Pen movement to the next character.
} glyph_t;

/**
 * @brief One font size packed into one image
 */
typedef struct {
  packer_t packer;              // Where each glyph went.
  glyph_t glyphs[ATLAS_GLYPHS]; // Indexed by character - ATLAS_FIRST.
  Image image;                  // Pixels in main memory.
  Texture2D texture;            // The same pixels on the GPU.
} atlas_t;

/**
 * @brief Pack glyph pictures into the atlas image
 *
 * Needs no window. Characters outside the stored range are skipped.
 *
 * @param a atlas to fill
 * @param src glyph pictures and metrics
 * @param count number of glyphs in src
 * @return false when the glyphs do not fit
 */
bool atlas_build(atlas_t *a, const GlyphInfo *src, int count);

/**
 * @brief Copy the atlas image to the GPU
 *
 * @param a built atlas
 * @return none
 */
void atlas_upload(atlas_t *a);

/**
 * @brief Free the image and the texture
 *
 * @param a atlas
 * @return none
 */
void atlas_free(atlas_t *a);

/**
 * @brief Glyph for a character, or for '?' when it is not stored
 *
 * @param a atlas
 * @param c character
 * @return glyph
 */
const glyph_t *atlas_glyph(const atlas_t *a, char c);

/**
 * @brief Width of a piece of text in atlas pixels
 *
 * @param a atlas
 * @param text characters
 * @param len number of characters
 * @return width at scale 1
 */
float atlas_measure(const atlas_t *a, const char *text, int len);

/**
 * @brief Draw a piece of text from the atlas
 *
 * @param a uploaded atlas
 * @param text characters
 * @param len number of characters
 * @param pen top-left corner on the screen
 * @param scale screen pixels per atlas pixel
 * @param tint text color
 * @return none
 */
void atlas_text(const atlas_t *a, const char *text, int len, Vector2 pen,
                float scale, Color tint);

#endif // ATLAS_H
