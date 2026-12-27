/**
 * @file milestone.h
 * @brief Content, campaign and maps checked together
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

#ifndef MILESTONE_H
#define MILESTONE_H

#include "campaign.h"
#include "content.h"
#include "level_def.h"
#include "levellist.h"
#include "review.h"
#include "schema.h"
#include <stdbool.h>

/**
 * @brief Content milestone state; do not copy it, the list points at the
 * campaign
 */
typedef struct {
  review_t review;                 // Content review.
  content_table_t table;           // Content rows.
  campaign_t campaign;             // Levels in play order.
  levellist_t list;                // Level selection.
  level_def_t levels[CONTENT_MAX]; // One definition per campaign level.
  schema_map_t maps[CONTENT_MAX];  // Description of each level map.
  int maps_ok;                     // Levels whose map passed.
  const char *error;               // First problem, or "ok".
} content_milestone_t;

/**
 * @brief Review the content, build the campaign from it and check every level
 * map
 *
 * @param m state
 * @param text content text, may be NULL
 * @return true when everything passes
 */
bool milestone_build(content_milestone_t *m, const char *text);

/**
 * @brief Build from a content file
 *
 * @param m state
 * @param path file path
 * @return true when everything passes
 */
bool milestone_load(content_milestone_t *m, const char *path);

#endif // MILESTONE_H
