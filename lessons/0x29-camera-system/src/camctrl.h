/**
 * @file camctrl.h
 * @brief Header for the camera modes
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

#ifndef CAMCTRL_H
#define CAMCTRL_H

#include "raylib.h"

// Distance limits.
#define CAMCTRL_MIN 2.0f
#define CAMCTRL_MAX 20.0f
// Height of the follow camera above the target.
#define CAMCTRL_HEIGHT 3.0f

/**
 * @brief Camera behaviors
 */
typedef enum {
  CAM_ORBIT,  // Circle the target.
  CAM_FOLLOW, // Sit behind and above the target.
  CAM_MODES,  // Number of modes.
} cam_mode_t;

/**
 * @brief Camera state around one target
 */
typedef struct {
  Vector3 target;  // Point being looked at.
  float yaw;       // Horizontal angle in radians.
  float pitch;     // Elevation, used by orbit.
  float dist;      // Distance from the target.
  cam_mode_t mode; // Active mode.
} camctrl_t;

/**
 * @brief Start in orbit mode with sane defaults
 *
 * @param c camera
 * @return none
 */
void camctrl_init(camctrl_t *c);

/**
 * @brief Switch to the next mode
 *
 * @param c camera
 * @return none
 */
void camctrl_next(camctrl_t *c);

/**
 * @brief Change the distance, clamped to the limits
 *
 * @param c camera
 * @param delta amount in world units
 * @return none
 */
void camctrl_zoom(camctrl_t *c, float delta);

/**
 * @brief Eye position for the current mode
 *
 * @param c camera
 * @return position in world units
 */
Vector3 camctrl_position(const camctrl_t *c);

/**
 * @brief Move a point toward a goal with exponential smoothing
 *
 * @param current current point
 * @param goal wanted point
 * @param rate higher is faster, 0 never moves
 * @param dt seconds since the last frame
 * @return smoothed point
 */
Vector3 camctrl_smooth(Vector3 current, Vector3 goal, float rate, float dt);

#endif // CAMCTRL_H
