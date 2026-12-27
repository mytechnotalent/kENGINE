/**
 * @file art.c
 * @brief Images made in code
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

#include "art.h"
#include <math.h>

// Radius of the sprite's body in pixels.
#define BODY 10
// Row of the body's center. The body touches the bottom of the frame.
#define BODY_Y (ART_FRAME - 1 - BODY)
// Brick size in pixels, mortar included.
#define BRICK_W 32
#define BRICK_H 16
// Wall image size in pixels.
#define WALL_PX_W 64
#define WALL_PX_H 128

/**
 * @brief Draw one rotation frame into the sheet
 *
 * @param img sheet image
 * @param i frame index
 * @return none
 */
static void draw_frame(Image *img, int i) {
  int x = i * ART_FRAME + ART_FRAME / 2;
  float a = (float)i * (2.0f * PI / (float)ART_FRAMES);
  int dx = (int)roundf(BODY * sinf(a)), dy = (int)roundf(BODY * cosf(a));
  ImageDrawCircle(img, x, BODY_Y, BODY, MAROON);
  ImageDrawLine(img, x, BODY_Y, x + dx, BODY_Y + dy, WHITE);
}

Image art_sheet(void) {
  Image img = GenImageColor(ART_FRAME * ART_FRAMES, ART_FRAME, BLANK);
  for (int i = 0; i < ART_FRAMES; ++i)
    draw_frame(&img, i);
  return img;
}

/**
 * @brief Draw one row of bricks, odd rows shifted by half a brick
 *
 * @param img wall image
 * @param row row index from the top
 * @return none
 */
static void draw_row(Image *img, int row) {
  Color brick = {150, 75, 60, 255};
  for (int x = -(row % 2) * BRICK_W / 2; x < WALL_PX_W; x += BRICK_W)
    ImageDrawRectangle(img, x + 1, row * BRICK_H + 1, BRICK_W - 2, BRICK_H - 2,
                       brick);
}

Image art_bricks(void) {
  Image img = GenImageColor(WALL_PX_W, WALL_PX_H, LIGHTGRAY);
  for (int row = 0; row < WALL_PX_H / BRICK_H; ++row)
    draw_row(&img, row);
  return img;
}
