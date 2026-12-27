/**
 * @file reload.h
 * @brief Header for the reload animation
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

#ifndef RELOAD_H
#define RELOAD_H

// Frames in the reload animation.
#define RELOAD_FRAMES 12
// Highest the gun dips, in pixels.
#define RELOAD_DIP 60.0f
// Progress where the magazine is swapped.
#define RELOAD_INSERT 0.35f
#define RELOAD_UP 0.65f

/**
 * @brief Stages of a reload
 */
typedef enum {
  RELOAD_DOWN, // Gun lowers.
  RELOAD_SWAP, // Magazine out and in.
  RELOAD_RISE, // Gun returns.
} reload_stage_t;

/**
 * @brief One frame of the reload's presentation
 */
typedef struct {
  reload_stage_t stage; // Which part.
  int frame;            // Sprite frame.
  float dip;            // Pixels lowered.
} reload_pose_t;

/**
 * @brief Map reload progress to a pose
 *
 * The progress comes from the weapon's own timer, so the picture and the
 * ammo refill cannot disagree. Values outside 0..1 are clamped.
 *
 * @param progress done fraction of the reload, 0 at the start
 * @param out receives the pose
 * @return none
 */
void reload_pose(float progress, reload_pose_t *out);

#endif // RELOAD_H
