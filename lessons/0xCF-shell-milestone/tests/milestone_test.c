/**
 * @file milestone_test.c
 * @brief A whole evening with the game, played by the bot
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
#include "bot.h"
#include "ending.h"
#include "intro.h"
#include "player.h"
#include "savegame.h"
#include "settings.h"
#include "shell.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Step of level two in which the game is saved.
#define SAVE_AT 701
// File used by the test.
#define PATH "build/slot.sav"

// The three things the player presses in a menu.
static const press_t DOWN = {.move = 1}, ENTER = {.enter = true};
static const press_t BACK = {.back = true};
// The same parts that game.c has.
static shell_t shell;
static flow_t flow;
static sim_t sim;
static intro_t intro;
static bot_t bot;

/**
 * @brief Load the current level, as game.c does
 *
 * @param none
 * @return none
 */
static void enter_level(void) {
  assert(flow_enter(&flow, &sim));
  memset(&bot, 0, sizeof(bot)), shell_go(&shell, SCR_PLAY);
}

/**
 * @brief Load the saved game, as game.c does
 *
 * The bot starts new in the middle of the level.
 *
 * @param none
 * @return none
 */
static void load_game(void) {
  assert(save_read(PATH, &flow, &sim));
  bot = (bot_t){0}, shell_go(&shell, SCR_PLAY);
}

/**
 * @brief Do what the shell asks for
 *
 * @param c command
 * @param row row it belongs to
 * @return none
 */
static void obey(command_t c, int row) {
  if (c == CMD_NEW)
    flow_new(&flow, row), intro = (intro_t){0};
  if (c == CMD_SAVE)
    assert(save_write(PATH, &flow, &sim));
  if (c == CMD_LOAD)
    load_game();
}

/**
 * @brief Press one key in a menu
 *
 * @param p key
 * @return none
 */
static void press(press_t p) {
  int row;
  command_t c = shell_input(&shell, p, &row);
  obey(c, row);
}

/**
 * @brief Go down to a row by its text, press Enter and check the new screen
 *
 * @param text row
 * @param to expected screen
 * @return none
 */
static void choose(const char *text, screen_t to) {
  int count;
  const row_t *rows = shell_rows(shell.screen, &count);
  for (int i = 0; strcmp(rows[shell.pick].text, text) != 0; ++i)
    press(DOWN), assert(i < count);
  press(ENTER), assert(shell.screen == to);
}

/**
 * @brief Read the story, one press after the other
 *
 * @param none
 * @return none
 */
static void read_story(void) {
  int presses = 1;
  assert(shell.screen == SCR_INTRO);
  while (!intro_tick(&intro, true, SIM_DT))
    ++presses;
  assert(presses == 6), enter_level();
}

/**
 * @brief Let the bot play until a step or the end of the level
 *
 * @param until last step
 * @return none
 */
static void play(int until) {
  assert(shell.screen == SCR_PLAY);
  while (sim.status == SIM_PLAYING && sim.tick < until) {
    cmd_t c = bot_think(&bot, &sim);
    sim_tick(&sim, &c);
  }
}

/**
 * @brief Save in a pause and leave, then forget the whole game
 *
 * @param none
 * @return none
 */
static void save_and_leave(void) {
  shell_go(&shell, SCR_PAUSE), choose("Save game", SCR_SAVE);
  choose("Slot 1", SCR_SAVE), press(BACK), choose("Leave game", SCR_TITLE);
  memset(&sim, 0, sizeof(sim)), memset(&flow, 0, sizeof(flow));
}

/**
 * @brief Save, leave, and load from the title
 *
 * @param none
 * @return none
 */
static void save_and_load(void) {
  Vector2 pos = sim.player.pos;
  save_and_leave(), choose("Load game", SCR_LOAD);
  choose("Slot 1", SCR_PLAY);
  assert(sim.player.pos.x == pos.x && sim.player.pos.y == pos.y);
  assert(sim.tick == SAVE_AT && flow.level == 1 && flow.carrying);
}

/**
 * @brief Lose level three on purpose and try it again
 *
 * @param none
 * @return none
 */
static void lose_once(void) {
  int bullets = flow.carry.ammo[AMMO_BULLETS];
  play(300), player_hurt(&sim, 10000.0f), assert(sim.status == SIM_DEAD);
  shell_go(&shell, SCR_DEAD), choose("Try again", SCR_PLAY), enter_level();
  assert(sim.tick == 0 && sim.player.ammo[AMMO_BULLETS] == bullets);
  assert(sim.player.health.hp == flow.carry.health.hp);
}

/**
 * @brief Finish the current level and show its results
 *
 * @param none
 * @return none
 */
static void finish_level(void) {
  play(60 * 600), assert(sim.status == SIM_DONE);
  shell_go(&shell, flow_finish(&flow, &sim) ? SCR_TALLY : SCR_ENDING);
  printf("%d %-14s %5s  kills %d of %d  health %.0f\n", flow.level,
         CAMPAIGN[flow.level - 1].name, ending_time(sim.tick), sim.tally.kills,
         sim.tally.enemies, (double)sim.player.health.hp);
}

/**
 * @brief Go on from the results of a level and finish the next one
 *
 * @param level level number from 0
 * @return none
 */
static void next_level(int level) {
  assert(shell.screen == SCR_TALLY && flow.level == level), enter_level();
  if (level == 1)
    play(SAVE_AT), save_and_load();
  if (level == 2)
    lose_once();
  finish_level();
}

/**
 * @brief From the title through the menus and the story to the end of level one
 *
 * @param none
 * @return none
 */
static void begin_run(void) {
  shell_go(&shell, SCR_TITLE), choose("New game", SCR_SKILL);
  choose("Normal", SCR_INTRO), read_story(), finish_level();
}

/**
 * @brief The results of the run, then the title, then quit
 *
 * @param none
 * @return none
 */
static void end_run(void) {
  int row = 3;
  assert(shell.screen == SCR_ENDING && flow.level == CAMPAIGN_COUNT);
  printf("run %s  score %d  rank %s\n", ending_time(flow.ticks),
         flow.total.score, ending_rank(&flow.total));
  shell_go(&shell, SCR_TITLE), assert(!shell.playing && shell.pick == 0);
  shell.pick = row, assert(shell_input(&shell, ENTER, &row) == CMD_QUIT);
}

int main(void) {
  begin_run();
  for (int level = 1; level < CAMPAIGN_COUNT; ++level)
    next_level(level);
  end_run();
  printf("milestone: title, six levels, save, load, defeat, ending: ok\n");
  return 0;
}
