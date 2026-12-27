/**
 * @file levellist.h
 * @brief Header for level list navigation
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

#ifndef LEVELLIST_H
#define LEVELLIST_H

#include "campaign.h"
#include <stdbool.h>

/**
 * @brief Level list state
 */
typedef struct {
  const campaign_t *camp; // Campaign.
  int selected;           // Selected index.
} levellist_t;

/**
 * @brief Start a level list
 *
 * @param l list
 * @param c campaign
 * @return none
 */
void levellist_init(levellist_t *l, const campaign_t *c);

/**
 * @brief Move selection down
 *
 * @param l list
 * @return none
 */
void levellist_next(levellist_t *l);

/**
 * @brief Move selection up
 *
 * @param l list
 * @return none
 */
void levellist_prev(levellist_t *l);

/**
 * @brief Selected name
 *
 * @param l list
 * @return name, or NULL
 */
const char *levellist_selected(const levellist_t *l);

/**
 * @brief Selected index
 *
 * @param l list
 * @return index
 */
int levellist_index(const levellist_t *l);

#endif // LEVELLIST_H
