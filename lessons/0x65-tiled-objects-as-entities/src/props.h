/**
 * @file props.h
 * @brief Header for reading object properties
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

#ifndef PROPS_H
#define PROPS_H

#include <stdbool.h>

// Maximum objects read.
#define PROPS_MAX 32
// Maximum type length including the terminator.
#define PROPS_TYPE 32

/**
 * @brief One object with its gameplay properties
 */
typedef struct {
  int x, y;              // Cell.
  char type[PROPS_TYPE]; // Copied type name.
  int hp;                // Health, default 1.
  float speed;           // Speed, default 0.
} props_t;

/**
 * @brief All objects from the things layer
 */
typedef struct {
  props_t items[PROPS_MAX]; // Objects.
  int count;                // Objects read.
} props_list_t;

/**
 * @brief Parse the things layer with its custom properties
 *
 * Missing hp and speed properties take defaults. The layer may be absent.
 * The player_start object is skipped, because the player is not one of these
 * entities.
 *
 * @param out list
 * @param json map text
 * @return false when the JSON does not parse or tilewidth is below 1
 */
bool props_load(props_list_t *out, const char *json);

#endif // PROPS_H
