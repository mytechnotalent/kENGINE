/**
 * @file qa_rules.c
 * @brief Rules that every map must keep
 * @author Kevin Thomas
 * @date December 26, 2026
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

#include "qa_rules.h"
#include <string.h>

// Half width and height used to test the place of a thing.
#define THING_RADIUS 0.3f
#define THING_HEIGHT 1.0f

bool rule_start(const sim_t *s) {
  return level_fits(&s->level, s->player.pos, s->player.z, PLAYER_RADIUS,
                    PLAYER_HEIGHT);
}

/**
 * @brief Whether a map contains a thing of one type
 *
 * @param m map
 * @param type Tiled object type
 * @return true when at least one is placed
 */
static bool has_thing(const tiled_map_t *m, const char *type) {
  for (int i = 0; i < m->thing_count; ++i)
    if (strcmp(m->things[i].type, type) == 0)
      return true;
  return false;
}

/**
 * @brief Whether the key for one line can be found
 *
 * @param m map
 * @param special line action
 * @return true for lines without a lock too
 */
static bool key_exists(const tiled_map_t *m, int special) {
  if (special < SP_DOOR_RED || special > SP_DOOR_YELLOW)
    return true;
  return has_thing(m, KINDS[K_KEY_RED + special - SP_DOOR_RED].type);
}

bool rule_keys(const sim_t *s) {
  const tiled_map_t *m = &s->level.map;
  for (int i = 0; i < m->line_count; ++i)
    if (!key_exists(m, m->lines[i].special))
      return false;
  return true;
}

bool rule_exit(const sim_t *s) {
  for (int i = 0; i < s->level.map.line_count; ++i)
    if (s->level.map.lines[i].special == SP_EXIT)
      return true;
  return false;
}

/**
 * @brief Whether a line needs a sector to act on
 *
 * @param special line action
 * @return true for doors, lifts and teleporters
 */
static bool needs_tag(int special) {
  return special != SP_NONE && special != SP_EXIT && special != SP_SECRET;
}

bool rule_tags(const sim_t *s) {
  const linedef_t *l = s->level.map.lines, *end = l + s->level.map.line_count;
  Vector2 unused;
  for (; l < end; ++l)
    if (needs_tag(l->special) && !level_tag_center(&s->level, l->tag, &unused))
      return false;
  return true;
}

bool rule_things(const sim_t *s) {
  for (const ent_t *e = s->ents; e < s->ents + ENT_MAX; ++e)
    if (e->kind != K_NONE &&
        !level_fits(&s->level, e->pos, e->z, THING_RADIUS, THING_HEIGHT))
      return false;
  return true;
}
