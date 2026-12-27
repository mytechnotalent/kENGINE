/**
 * @file inputbuf.h
 * @brief Header for the input buffer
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
 * FROM, CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#ifndef INPUTBUF_H
#define INPUTBUF_H

#include <stdbool.h>

// Maximum buffered presses.
#define BUF_MAX 8

/**
 * @brief One buffered press
 */
typedef struct {
  int action; // Action id.
  float time; // Seconds remaining.
} buf_item_t;

/**
 * @brief A ring of recent presses
 */
typedef struct {
  buf_item_t items[BUF_MAX]; // Ring slots.
  int head;                  // Oldest.
  int count;                 // Stored.
} inputbuf_t;

/**
 * @brief Empty the buffer
 *
 * @param b buffer
 * @return none
 */
void buf_init(inputbuf_t *b);

/**
 * @brief Record a press
 *
 * @param b buffer
 * @param action action id
 * @param lifetime seconds it stays valid
 * @return false when full or invalid
 */
bool buf_push(inputbuf_t *b, int action, float lifetime);

/**
 * @brief Age every press and drop the expired ones
 *
 * @param b buffer
 * @param dt seconds since the last frame
 * @return none
 */
void buf_age(inputbuf_t *b, float dt);

/**
 * @brief Whether an action is buffered
 *
 * @param b buffer
 * @param action action id
 * @return true when present
 */
bool buf_has(const inputbuf_t *b, int action);

/**
 * @brief Remove the oldest press of an action
 *
 * @param b buffer
 * @param action action id
 * @return true when one was removed
 */
bool buf_consume(inputbuf_t *b, int action);

/**
 * @brief Remaining time of the newest press of an action
 *
 * @param b buffer
 * @param action action id
 * @return seconds, 0 when absent
 */
float buf_time(const inputbuf_t *b, int action);

#endif // INPUTBUF_H
