/**
 * @file mover.h
 * @brief Header for the moving-height state machine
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

#ifndef MOVER_H
#define MOVER_H

#include <stdbool.h>

/**
 * @brief Phases of a mover
 */
typedef enum {
  MOVE_CLOSED,  // At the low height.
  MOVE_OPENING, // Rising.
  MOVE_OPEN,    // At the high height, waiting.
  MOVE_CLOSING, // Falling.
} move_state_t;

/**
 * @brief A height that moves between two stops
 */
typedef struct {
  float height;       // Current height.
  float low;          // Closed height.
  float high;         // Open height.
  float speed;        // Units per second.
  float wait;         // Seconds to stay open.
  float timer;        // Time in the current phase.
  move_state_t state; // Phase.
} mover_t;

/**
 * @brief Start closed at the low height
 *
 * @param m mover
 * @param low closed height
 * @param high open height
 * @param speed units per second
 * @param wait seconds to stay open
 * @return none
 */
void mover_init(mover_t *m, float low, float high, float speed, float wait);

/**
 * @brief Ask to open, reverse a close, or restart the wait
 *
 * @param m mover
 * @return none
 */
void mover_trigger(mover_t *m);

/**
 * @brief Advance the mover
 *
 * @param m mover
 * @param dt seconds since the last frame
 * @return none
 */
void mover_update(mover_t *m, float dt);

/**
 * @brief How far open, 0 at low and 1 at high
 *
 * @param m mover
 * @return fraction
 */
float mover_fraction(const mover_t *m);

/**
 * @brief Whether the mover blocks a passage, less than half open
 *
 * @param m mover
 * @return true when blocking
 */
bool mover_blocking(const mover_t *m);

/**
 * @brief Name of the current phase
 *
 * @param m mover
 * @return short name
 */
const char *mover_state_name(const mover_t *m);

#endif // MOVER_H
