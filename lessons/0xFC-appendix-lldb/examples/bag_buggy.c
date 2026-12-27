/**
 * @file bag_buggy.c
 * @brief The same bag with three planted bugs, for the debugger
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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
 * @brief Put an item into the bag
 *
 * @param b bag
 * @param item item number
 * @return none
 */
static void bag_add(bag_t *b, int item) {
  b->items[b->count] = item;
  b->count = b->count + 1;
}

/**
 * @brief Make a label in memory of its own
 *
 * @param b bag
 * @return text to release with free
 */
static char *bag_label(const bag_t *b) {
  char text[32];
  snprintf(text, sizeof(text), "%d of %d", b->count, BAG_SIZE);
  char *copy = malloc(strlen(text));
  strcpy(copy, text);
  return copy;
}

int main(void) {
  bag_t bag = {{0}, 100, 0};
  for (int item = 1; item <= 5; ++item) {
    bag_add(&bag, item);
    printf("bag %s, health %d\n", bag_label(&bag), bag.hp);
  }
  return 0;
}
