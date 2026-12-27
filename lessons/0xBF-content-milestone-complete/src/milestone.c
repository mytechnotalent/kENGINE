/**
 * @file milestone.c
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

#include "milestone.h"
#include "campaign_build.h"
#include "content_load.h"
#include "level_map.h"
#include <stddef.h>
#include <string.h>

/**
 * @brief Remember the first problem only
 *
 * @param m state
 * @param error message, "ok" is ignored
 * @return none
 */
static void note(content_milestone_t *m, const char *error) {
  if (strcmp(m->error, "ok") == 0)
    m->error = error;
}

/**
 * @brief Load the rows and take the level order from them
 *
 * @param m state
 * @param text content text
 * @return none
 */
static void build_campaign(content_milestone_t *m, const char *text) {
  content_init(&m->table);
  content_load_text(&m->table, text);
  if (campaign_from_table(&m->campaign, &m->table) == 0)
    note(m, "no level rows");
  levellist_init(&m->list, &m->campaign);
}

/**
 * @brief Check the map of one level
 *
 * @param m state
 * @param i level index
 * @return none
 */
static void check_map(content_milestone_t *m, int i) {
  const char *err = level_map_check(&m->levels[i], &m->maps[i]);
  if (strcmp(err, "ok") == 0)
    m->maps_ok++;
  note(m, err);
}

/**
 * @brief Check the map of every level
 *
 * @param m state with a table
 * @return true when every campaign level passed
 */
static bool check_maps(content_milestone_t *m) {
  int n = level_defs_from(&m->table, m->levels, CONTENT_MAX);
  for (int i = 0; i < n; ++i)
    check_map(m, i);
  if (m->maps_ok != m->campaign.count)
    note(m, "a level has no usable map");
  return m->maps_ok > 0 && strcmp(m->error, "ok") == 0;
}

bool milestone_build(content_milestone_t *m, const char *text) {
  *m = (content_milestone_t){.error = "ok"};
  if (!review_run(&m->review, text))
    note(m, "content review failed");
  build_campaign(m, text);
  return check_maps(m);
}

bool milestone_load(content_milestone_t *m, const char *path) {
  char text[CONTENT_FILE_MAX];
  bool read = content_read_file(path, text, sizeof(text));
  return milestone_build(m, read ? text : NULL);
}
