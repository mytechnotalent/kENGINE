/**
 * @file rotation.h
 * @brief Header for rotation frame selection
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

#ifndef ROTATION_H
#define ROTATION_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief Index of the rotation frame showing a sprite from an eye
 *
 * Frame 0 means the eye is on the +x side; indices increase with the angle
 * from +x toward +y (clockwise on screen).
 *
 * @param eye viewer position on the map plane
 * @param at sprite position
 * @param rotations number of frames, at least 1
 * @return frame in 0..rotations-1
 */
int rotation_frame(Vector2 eye, Vector2 at, int rotations);

/**
 * @brief Whether a frame is drawn mirrored from its stored half
 *
 * @param frame frame index
 * @param rotations number of frames
 * @return true when the frame uses the mirrored stored frame
 */
bool rotation_mirror(int frame, int rotations);

/**
 * @brief Stored frame for a rotation frame
 *
 * Frames up to half are stored as-is; later frames reuse the earlier ones,
 * mirrored.
 *
 * @param frame frame index
 * @param rotations number of frames
 * @return stored frame index, 0..rotations/2
 */
int rotation_stored(int frame, int rotations);

/**
 * @brief Source rectangle of one cell in a rotation sheet
 *
 * @param rotation rotation frame, the row
 * @param anim animation frame, the column
 * @param fw cell width
 * @param fh cell height
 * @return source rectangle
 */
Rectangle rotation_rect(int rotation, int anim, int fw, int fh);

/**
 * @brief Source rectangle of a stored frame in a one-row sheet
 *
 * @param cell cell index in the sheet
 * @param size cell size in pixels
 * @param mirror flip the picture left to right
 * @return source rectangle, with a negative width when mirrored
 */
Rectangle rotation_source(int cell, int size, bool mirror);

#endif // ROTATION_H
