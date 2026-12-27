/**
 * @file bag.h
 * @brief Header for the bag of a player
 * @author Kevin Thomas
 * @date December 26, 2026
 *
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

#ifndef BAG_H
#define BAG_H

#include <stdbool.h>

// Most items in a bag.
#define BAG_SIZE 4

/**
 * @brief Items of a player, and the health stored right behind them
 */
typedef struct {
  int items[BAG_SIZE]; // Item numbers.
  int hp;              // Health of the player.
  int count;           // Items stored.
} bag_t;

/**
 * @brief Start with an empty bag
 *
 * @param b bag
 * @param hp health at the start
 * @return none
 */
void bag_init(bag_t *b, int hp);

/**
 * @brief Put an item into the bag
 *
 * @param b bag
 * @param item item number
 * @return false when the bag is full
 */
bool bag_add(bag_t *b, int item);

/**
 * @brief Make a label such as "4 of 4" in memory of its own
 *
 * @param b bag
 * @return text to release with free, or NULL without memory
 */
char *bag_label(const bag_t *b);

#endif // BAG_H
