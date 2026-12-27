/**
 * @file qa_test.c
 * @brief Tests of the quality checklist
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

#include "campaign.h"
#include "qa.h"
#include "qa_rules.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Level that the tests break on purpose.
static sim_t s;

/**
 * @brief Load a level of the campaign in its good state
 *
 * @param level number from 0
 * @return none
 */
static void load(int level) { assert(sim_load(&s, CAMPAIGN[level].file, 1)); }

/**
 * @brief Remove every thing of one type from the map
 *
 * @param type Tiled object type
 * @return number of things removed
 */
static int remove_type(const char *type) {
  int n = 0;
  for (int i = 0; i < s.level.map.thing_count; ++i)
    if (strcmp(s.level.map.things[i].type, type) == 0)
      s.level.map.things[i].type[0] = '\0', ++n;
  return n;
}

/**
 * @brief Change the action of every line of one kind
 *
 * @param from action to look for
 * @param to new action
 * @return number of lines changed
 */
static int change_lines(int from, int to) {
  int n = 0;
  for (int i = 0; i < s.level.map.line_count; ++i)
    if (s.level.map.lines[i].special == from)
      s.level.map.lines[i].special = to, ++n;
  return n;
}

/**
 * @brief The key rule fails when the key is taken out of the map
 *
 * @param none
 * @return none
 */
static void test_keys(void) {
  load(0);
  assert(rule_keys(&s));
  assert(remove_type("key_red") == 1);
  assert(!rule_keys(&s));
}

/**
 * @brief The exit rule fails when the exit does nothing
 *
 * @param none
 * @return none
 */
static void test_exit(void) {
  load(0);
  assert(rule_exit(&s));
  assert(change_lines(SP_EXIT, SP_NONE) > 0);
  assert(!rule_exit(&s));
}

/**
 * @brief The tag rule fails when a door leads to nothing
 *
 * @param none
 * @return none
 */
static void test_tags(void) {
  load(3);
  assert(rule_tags(&s));
  for (int i = 0; i < s.level.map.line_count; ++i)
    if (s.level.map.lines[i].special == SP_TELEPORT)
      s.level.map.lines[i].tag = 99;
  assert(!rule_tags(&s));
}

/**
 * @brief The place rules fail for a thing or a player inside a wall
 *
 * @param none
 * @return none
 */
static void test_places(void) {
  load(0);
  assert(rule_things(&s) && rule_start(&s));
  s.ents[0].pos = (Vector2){0.5f, 0.5f};
  assert(!rule_things(&s) && rule_start(&s));
  s.player.pos = (Vector2){0.5f, 0.5f};
  assert(!rule_start(&s));
}

/**
 * @brief A missing and an empty file are both named
 *
 * @param none
 * @return none
 */
static void test_files(void) {
  const char *files[] = {"assets/tiles.png", "build/empty.png"};
  char note[QA_NOTE];
  remove("build/empty.png");
  assert(!qa_files(files, 2, note) && strstr(note, "empty.png"));
  fclose(fopen("build/empty.png", "wb"));
  assert(!qa_files(files, 2, note) && qa_files(files, 1, note));
}

/**
 * @brief A map that does not keep a rule fails the line of the list
 *
 * @param level level as loaded
 * @return false for the map with the boss
 */
static bool no_boss(const sim_t *level) {
  for (int i = 0; i < ENT_MAX; ++i)
    if (level->ents[i].kind == K_BOSS)
      return false;
  return true;
}

/**
 * @brief The list reports the first map that breaks a rule
 *
 * @param none
 * @return none
 */
static void test_report(void) {
  char note[QA_NOTE];
  qa_item_t item = {"no boss", no_boss, NULL};
  assert(!qa_check(&item, note));
  assert(strcmp(note, "assets/maps/level6.json breaks the rule") == 0);
}

/**
 * @brief The real game passes every line, and every line can be run
 *
 * @param none
 * @return none
 */
static void test_game(void) {
  char note[QA_NOTE];
  assert(qa_count() == 10);
  for (int i = 0; i < qa_count(); ++i) {
    assert((qa_item(i)->rule == NULL) != (qa_item(i)->run == NULL));
    assert(qa_check(qa_item(i), note));
  }
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_keys(), test_exit(), test_tags();
  test_places(), test_files(), test_report();
  test_game();
  puts("qa: every rule can fail, and the game passes all of them");
  return 0;
}
