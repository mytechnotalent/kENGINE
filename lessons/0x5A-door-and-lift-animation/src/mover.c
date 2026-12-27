/**
 * @file mover.c
 * @brief The moving-height state machine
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

#include "mover.h"
#include "raymath.h"
#include <math.h>

// Names by phase.
static const char *NAMES[] = {"closed", "opening", "open", "closing"};

void mover_init(mover_t *m, float low, float high, float speed, float wait) {
  m->height = low;
  m->low = low, m->high = high;
  m->speed = speed, m->wait = wait;
  m->timer = 0.0f, m->state = MOVE_CLOSED;
}

void mover_trigger(mover_t *m) {
  if (m->state == MOVE_CLOSED || m->state == MOVE_CLOSING)
    m->state = MOVE_OPENING;
  else if (m->state == MOVE_OPEN)
    m->timer = 0.0f;
}

/**
 * @brief Raise toward the high stop
 *
 * @param m mover
 * @param dt seconds
 * @return none
 */
static void rise(mover_t *m, float dt) {
  m->height = fminf(m->height + m->speed * dt, m->high);
  if (m->height >= m->high)
    m->state = MOVE_OPEN, m->timer = 0.0f;
}

/**
 * @brief Wait at the high stop, then start closing
 *
 * @param m mover
 * @param dt seconds
 * @return none
 */
static void hold(mover_t *m, float dt) {
  m->timer += dt;
  if (m->timer >= m->wait)
    m->state = MOVE_CLOSING;
}

/**
 * @brief Lower toward the low stop
 *
 * @param m mover
 * @param dt seconds
 * @return none
 */
static void sink(mover_t *m, float dt) {
  m->height = fmaxf(m->height - m->speed * dt, m->low);
  if (m->height <= m->low)
    m->state = MOVE_CLOSED;
}

void mover_update(mover_t *m, float dt) {
  if (m->state == MOVE_OPENING)
    rise(m, dt);
  else if (m->state == MOVE_OPEN)
    hold(m, dt);
  else if (m->state == MOVE_CLOSING)
    sink(m, dt);
}

float mover_fraction(const mover_t *m) {
  float span = m->high - m->low;
  return span > 0.0001f ? (m->height - m->low) / span : 0.0f;
}

bool mover_blocking(const mover_t *m) { return mover_fraction(m) < 0.5f; }

const char *mover_state_name(const mover_t *m) { return NAMES[m->state]; }
