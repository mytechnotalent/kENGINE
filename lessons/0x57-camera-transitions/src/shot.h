/**
 * @file shot.h
 * @brief Header for camera shots and transitions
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

#ifndef SHOT_H
#define SHOT_H

#include "raylib.h"
#include <stdbool.h>

// Maximum shots.
#define SHOT_MAX 8

/**
 * @brief One camera framing
 */
typedef struct {
  Vector3 pos;    // Eye position.
  Vector3 target; // Look-at point.
  float fov;      // Vertical field of view.
  float duration; // Seconds to reach this shot.
} shot_t;

/**
 * @brief Shot list and the active transition
 */
typedef struct {
  shot_t shots[SHOT_MAX]; // Shots.
  int count;              // Shots added.
  int from;               // Shot being left.
  int to;                 // Shot being entered.
  shot_t start;           // View the blend starts from.
  float time;             // Seconds into the transition.
  bool active;            // A transition is running.
} cut_t;

/**
 * @brief Empty the shot list
 *
 * @param c shots
 * @return none
 */
void cut_init(cut_t *c);

/**
 * @brief Add a shot
 *
 * @param c shots
 * @param s shot
 * @return false when full
 */
bool cut_add(cut_t *c, shot_t s);

/**
 * @brief Start blending from one shot to another
 *
 * @param c shots
 * @param from source index
 * @param to destination index
 * @return false on invalid or equal indices
 */
bool cut_play(cut_t *c, int from, int to);

/**
 * @brief Blend to a shot from wherever the camera is now
 *
 * @param c cut state
 * @param to shot index
 * @return false when the index is bad or the camera already rests there
 */
bool cut_to(cut_t *c, int to);

/**
 * @brief Advance the transition
 *
 * @param c shots
 * @param dt seconds since the last frame
 * @return none
 */
void cut_update(cut_t *c, float dt);

/**
 * @brief Current camera, interpolated while transitioning
 *
 * @param c shots
 * @return sampled shot, duration zero
 */
shot_t cut_sample(const cut_t *c);

/**
 * @brief Smooth ease in and out
 *
 * @param t fraction, clamped to 0..1
 * @return eased fraction
 */
float ease_in_out(float t);

#endif // SHOT_H
