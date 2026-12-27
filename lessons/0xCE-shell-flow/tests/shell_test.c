/**
 * @file shell_test.c
 * @brief Tests for the table of menus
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

#include "binds.h"
#include "savegame.h"
#include "settings.h"
#include "shell.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// The four things a player can press in a menu.
static const press_t DOWN = {.move = 1}, RIGHT = {.step = 1};
static const press_t ENTER = {.enter = true}, BACK = {.back = true};

/**
 * @brief Press Enter on a row
 *
 * @param s shell
 * @param row row number
 * @return command
 */
static command_t choose(shell_t *s, int row) {
  int got;
  while (s->pick != row)
    shell_input(s, DOWN, &got);
  command_t c = shell_input(s, ENTER, &got);
  return assert(got == row), c;
}

/**
 * @brief Press Escape
 *
 * @param s shell
 * @return screen afterwards
 */
static screen_t back(shell_t *s) {
  int row;
  assert(shell_input(s, BACK, &row) == CMD_NONE);
  return s->screen;
}

/**
 * @brief Number of rows of a screen
 *
 * @param s screen
 * @return rows
 */
static int rows_of(screen_t s) {
  int count;
  return shell_rows(s, &count), count;
}

/**
 * @brief The tables agree: rows, options, keys, slots and difficulties
 *
 * @param none
 * @return none
 */
static void test_counts(void) {
  assert(rows_of(SCR_OPTIONS) == OPT_COUNT + 1);
  assert(rows_of(SCR_KEYS) == ACT_COUNT);
  assert(rows_of(SCR_LOAD) == SAVE_SLOTS && rows_of(SCR_SAVE) == SAVE_SLOTS);
  assert(rows_of(SCR_SKILL) == 3);
  for (int i = 0; i < SCR_COUNT; ++i)
    assert((rows_of(i) > 0) == (i < SCR_INTRO) && rows_of(i) <= ROWS_MAX);
}

/**
 * @brief Every menu has a title, the other screens have none
 *
 * @param none
 * @return none
 */
static void test_titles(void) {
  for (int i = 0; i < SCR_COUNT; ++i)
    assert((strlen(shell_title(i)) > 0) == (i < SCR_INTRO));
}

/**
 * @brief Mark every screen that the rows of the marked screens lead to
 *
 * @param seen flags per screen
 * @return none
 */
static void follow_rows(bool seen[SCR_COUNT]) {
  int count;
  for (int i = 0; i < SCR_COUNT; ++i) {
    const row_t *rows = shell_rows(i, &count);
    for (int r = 0; seen[i] && r < count; ++r)
      seen[rows[r].to] = true;
  }
}

/**
 * @brief The rows lead from the title and from a pause to every menu
 *
 * The game itself opens the pause, the defeat and the two result screens.
 * Three rounds are enough: title, options, keys.
 *
 * @param none
 * @return none
 */
static void test_reachable(void) {
  bool seen[SCR_COUNT] = {[SCR_TITLE] = true};
  follow_rows(seen), follow_rows(seen), follow_rows(seen);
  assert(seen[SCR_SKILL] && seen[SCR_LOAD] && seen[SCR_OPTIONS]);
  assert(seen[SCR_KEYS] && seen[SCR_INTRO] && !seen[SCR_SAVE]);
  seen[SCR_PAUSE] = true, follow_rows(seen);
  assert(seen[SCR_SAVE] && seen[SCR_PLAY]);
}

/**
 * @brief From the title: a new game on hard, and quit
 *
 * @param none
 * @return none
 */
static void test_new_game(void) {
  shell_t s = {0};
  assert(choose(&s, 0) == CMD_NONE && s.screen == SCR_SKILL && s.pick == 0);
  assert(choose(&s, 2) == CMD_NEW && s.screen == SCR_INTRO);
  shell_go(&s, SCR_TITLE);
  assert(choose(&s, 3) == CMD_QUIT);
}

/**
 * @brief Escape in the options leads back to where they were opened
 *
 * @param none
 * @return none
 */
static void test_back(void) {
  shell_t s = {0};
  choose(&s, 2), choose(&s, OPT_COUNT), assert(s.screen == SCR_KEYS);
  assert(back(&s) == SCR_OPTIONS && back(&s) == SCR_TITLE);
  shell_go(&s, SCR_PLAY), shell_go(&s, SCR_PAUSE), choose(&s, 3);
  assert(s.screen == SCR_OPTIONS && back(&s) == SCR_PAUSE);
  assert(back(&s) == SCR_PLAY && s.playing);
}

/**
 * @brief Leaving a game or losing it ends the game behind the menus
 *
 * @param none
 * @return none
 */
static void test_leave(void) {
  shell_t s = {0};
  shell_go(&s, SCR_PLAY), shell_go(&s, SCR_PAUSE), choose(&s, 4);
  assert(s.screen == SCR_TITLE && !s.playing);
  shell_go(&s, SCR_PLAY), shell_go(&s, SCR_DEAD), assert(!s.playing);
  assert(choose(&s, 0) == CMD_RETRY && s.screen == SCR_PLAY && s.playing);
}

/**
 * @brief The right key changes options and nothing else
 *
 * @param none
 * @return none
 */
static void test_change(void) {
  for (int i = 0; i < SCR_INTRO; ++i) {
    int row;
    shell_t s = {.screen = i};
    command_t want = i == SCR_OPTIONS ? CMD_CHANGE : CMD_NONE;
    assert(shell_input(&s, RIGHT, &row) == want && (int)s.screen == i);
  }
}

int main(void) {
  test_counts(), test_titles(), test_reachable(), test_new_game();
  test_back(), test_leave(), test_change();
  printf("shell: 8 menus from one table, every one reachable: ok\n");
  return 0;
}
