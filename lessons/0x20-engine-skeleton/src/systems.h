/**
 * @file systems.h
 * @brief Header for the ordered system list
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

#ifndef SYSTEMS_H
#define SYSTEMS_H

#include <stdbool.h>

// Maximum number of systems.
#define SYSTEMS_MAX 8

/**
 * @brief Per-frame update callback
 */
typedef void (*system_update_fn)(float dt);

/**
 * @brief Per-frame draw callback
 */
typedef void (*system_draw_fn)(void);

/**
 * @brief One pluggable engine system
 */
typedef struct {
  const char *name;        // Unique name.
  system_update_fn update; // Optional update.
  system_draw_fn draw;     // Optional draw.
  bool active;             // Whether it runs.
} system_t;

/**
 * @brief An ordered list of systems
 */
typedef struct {
  system_t items[SYSTEMS_MAX]; // Systems in run order.
  int count;                   // Number registered.
} systems_t;

/**
 * @brief Empty the list
 *
 * @param s systems
 * @return none
 */
void systems_init(systems_t *s);

/**
 * @brief Append a system
 *
 * @param s systems
 * @param sys system to copy, must have a name
 * @return false when full or the name exists
 */
bool systems_add(systems_t *s, const system_t *sys);

/**
 * @brief Index of a system by name
 *
 * @param s systems
 * @param name name
 * @return index, or -1
 */
int systems_find(const systems_t *s, const char *name);

/**
 * @brief Turn a system on or off
 *
 * @param s systems
 * @param name name
 * @param on new active flag
 * @return false when the name is unknown
 */
bool systems_set_active(systems_t *s, const char *name, bool on);

/**
 * @brief Run every active update in order
 *
 * @param s systems
 * @param dt seconds since the last frame
 * @return none
 */
void systems_update(systems_t *s, float dt);

/**
 * @brief Run every active draw in order
 *
 * @param s systems
 * @return none
 */
void systems_draw(systems_t *s);

/**
 * @brief Number of registered systems
 *
 * @param s systems
 * @return count
 */
int systems_count(const systems_t *s);

#endif // SYSTEMS_H
