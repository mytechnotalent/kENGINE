/**
 * @file main.c
 * @brief Fills a bag and shows what is in it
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

#include "bag.h"
#include <stdio.h>
#include <stdlib.h>

/**
 * @brief Print the label of a bag and the health behind it
 *
 * @param b bag
 * @return none
 */
static void show(const bag_t *b) {
  char *label = bag_label(b);
  printf("bag %s, health %d\n", label ? label : "?", b->hp);
  free(label);
}

int main(void) {
  bag_t bag;
  bag_init(&bag, 100);
  for (int item = 1; item <= 6; ++item)
    printf("item %d: %s\n", item, bag_add(&bag, item) ? "taken" : "bag full");
  show(&bag);
  return 0;
}
