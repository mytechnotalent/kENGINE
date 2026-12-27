/**
 * @file rotation.c
 * @brief Rotation frame selection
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#include "rotation.h"
#include "raymath.h"
#include <math.h>

int rotation_frame(Vector2 eye, Vector2 at, int rotations) {
  if (rotations <= 1)
    return 0;
  float turn = atan2f(eye.x - at.x, eye.y - at.y) / (2.0f * PI);
  int i = (int)roundf(turn * (float)rotations);
  return ((i % rotations) + rotations) % rotations;
}

bool rotation_mirror(int frame, int rotations) {
  return rotations > 1 && frame > rotations / 2;
}

int rotation_stored(int frame, int rotations) {
  if (rotations <= 1)
    return 0;
  int half = rotations / 2;
  return frame <= half ? frame : rotations - frame;
}

Rectangle rotation_rect(int rotation, int anim, int fw, int fh) {
  return (Rectangle){(float)(anim * fw), (float)(rotation * fh), (float)fw,
                     (float)fh};
}

Rectangle rotation_source(int cell, int size, bool mirror) {
  float w = mirror ? -(float)size : (float)size;
  return (Rectangle){(float)(cell * size), 0, w, (float)size};
}
