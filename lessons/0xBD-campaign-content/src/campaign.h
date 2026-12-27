/**
 * @file campaign.h
 * @brief Header for campaign content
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

#ifndef CAMPAIGN_H
#define CAMPAIGN_H

#include <stdbool.h>

// Maximum levels.
#define CAMPAIGN_MAX 16
// Maximum name length.
#define CAMPAIGN_NAME 32

/**
 * @brief A campaign level entry
 */
typedef struct {
  char name[CAMPAIGN_NAME]; // Level name.
} campaign_level_t;

/**
 * @brief A campaign
 */
typedef struct {
  campaign_level_t levels[CAMPAIGN_MAX]; // Levels in order.
  int count;                             // Number of levels.
} campaign_t;

/**
 * @brief Start an empty campaign
 *
 * @param c campaign
 * @return none
 */
void campaign_init(campaign_t *c);

/**
 * @brief Add a level name
 *
 * @param c campaign
 * @param name level name
 * @return true when added
 */
bool campaign_add(campaign_t *c, const char *name);

/**
 * @brief Get a level name
 *
 * @param c campaign
 * @param index index
 * @return name, or NULL
 */
const char *campaign_get(const campaign_t *c, int index);

/**
 * @brief Whether campaign is valid
 *
 * @param c campaign
 * @return true when valid
 */
bool campaign_valid(const campaign_t *c);

#endif // CAMPAIGN_H
