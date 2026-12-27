/**
 * @file debug.h
 * @brief Header for the monster lookup demo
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

#ifndef DEBUG_H
#define DEBUG_H

#include <stdbool.h>

// Number of monsters in the demo.
#define NUM_MONSTERS 4

/**
 * @brief One monster
 */
typedef struct {
  int id; // Entity id.
  int hp; // Health points.
} mobj_t;

/**
 * @brief Find a monster by id
 *
 * @param id entity id
 * @return monster, or NULL when it does not exist
 */
mobj_t *mobj_find(int id);

/**
 * @brief Damage a monster
 *
 * @param id entity id
 * @param amount damage
 * @return true when the monster exists
 */
bool mobj_damage(int id, int amount);

/**
 * @brief Run the demo
 *
 * @param none
 * @return 0 on success
 */
int debug_run(void);

#endif // DEBUG_H
