# Lesson 0xCF - Shell Milestone

> **Before you start:** [Lesson 0xCE - Shell Flow](chapter-0xCE-shell-flow.md)
>
> **Goal:** the end of this part: a complete game, from the title to the ending and back. To prove it, a test presses the same menu keys as a player and lets the bot play all six levels, with a save, a load and a defeat on the way. By the end you will be able to explain what an end-to-end test is, what it finds that small tests do not, and what it cannot see.
>
> **Files:** [`lessons/0xCF-shell-milestone/`](../lessons/0xCF-shell-milestone/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses. Walking, turning, firing and using can be changed in the options.

## What you need

- Lessons `0xC0` to `0xCE` finished
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| milestone | the point where a part of the work is complete and usable |
| end-to-end test | a test from the first step to the last, through all parts |
| integration | different parts working together |
| stand-in | a small replacement for a part that a test cannot use |
| coverage | how much of a program the tests have run |

## No new source, one new test

Look at the list of files: nothing in `src` is new. A milestone asks another question: do the parts work together? Here is what has come together since `0xC0`:

| Part | Lessons |
| --- | --- |
| six levels, doors, lifts, enemies, weapons, the last guard | `0xC0` to `0xC6` |
| the run from level to level | `0xC7` |
| story, title, options, keys | `0xC8` to `0xCB` |
| saving and loading | `0xCC` |
| results, rank and the table of menus | `0xCD`, `0xCE` |

Each lesson has tests for its own part. They all passed. Still, parts can fail together. A save can be perfect and be loaded into the wrong level. A pause can work and lose the run. Such mistakes live between the parts, and a small test never looks there.

## An evening with the game

The new test tells a story, and every step of it is checked:

1. The title. Choose "New game", then "Normal".
2. Read three pages with six presses.
3. The bot finishes the Gatehouse. The results appear.
4. In the second level the bot stops at step 701. Pause, "Save game", "Slot 1", back, "Leave game".
5. The test erases the whole run and level from memory.
6. "Load game", "Slot 1". The player stands exactly where they stood.
7. In the third level the player is beaten after 300 steps. "Try again" starts the level with the health and the bullets carried into it.
8. The bot finishes levels three to six.
9. The ending appears, then the title. "Quit" ends the program.

Step 5 is the important one. Without it a broken load could go unnoticed, because the old game would still be in memory.

## What the test uses, and what it replaces

The test uses the real shell, story, run, simulation, bot and save files. It cannot use `game.c`, because that file opens a window. So the test contains a small stand-in: `enter_level`, `load_game` and `obey` do what `resume`, `use_slot` and `execute` do in the game.

A stand-in has a price. If `game.c` handled "Load game" wrongly, this test would not notice. That is why the stand-in is as small as possible, and why `game.c` itself only connects parts and decides little. And it is why a person must still play the game.

## The code

```text
src/                    <- unchanged, the same 36 modules as in 0xCE
tests/
  milestone_test.c      <- new
```

These files did not change. Each one was explained in the lesson on the right:

| Files in `src/` | What they do | Lesson |
| --- | --- | --- |
| `json.h`, `json.c` | turns JSON text into values | `0x62` |
| `textfile.h`, `textfile.c` | reads a whole text file | `0x62` |
| `tiledmap.h`, `tiledmap.c` | reads a Tiled map | `0x62` |
| `sectors.h`, `sectors.c` | floor and ceiling heights per cell | `0x62` |
| `path.h`, `path.c` | shortest ways on a grid | `0x36` |
| `rng.h`, `rng.c` | random numbers from a seed | `0x0E` |
| `health.h`, `health.c` | health, armor and damage | `0x8A` |
| `ticker.h`, `ticker.c` | fixed steps from frame times | `0x0B` |
| `defs.h`, `defs.c` | tables of weapons, enemies and items | `0xC0` |
| `level.h`, `level.c` | a map in play: heights, collisions, sight | `0xC0` |
| `campaign.h`, `campaign.c` | the list of the six levels | `0xC0` |
| `sim.h`, `sim.c` | the whole state of a level and its step | `0xC1`, complete in `0xC6` |
| `player.h`, `player.c` | walking, looking, falling | `0xC1` |
| `mover.h`, `mover.c` | doors and lifts | `0xC1` |
| `lines.h`, `lines.c` | what happens when a line is used or crossed | `0xC1` |
| `world.h`, `world.c` | draws walls, floors and ceilings | `0xC1` |
| `item.h`, `item.c` | picking things up | `0xC2` |
| `sprites.h`, `sprites.c` | draws enemies and items | `0xC2` |
| `arms.h`, `arms.c` | weapons and ammunition | `0xC3` |
| `shot.h`, `shot.c` | bullets, rockets, fireballs | `0xC3` |
| `hud.h`, `hud.c` | status bar and weapon picture | `0xC3` |
| `view.h`, `view.c` | camera and the order of drawing | `0xC3` |
| `enemy.h`, `enemy.c` | what enemies do | `0xC4` |
| `audio.h`, `audio.c` | plays the sounds | `0xC5` |
| `bot.h`, `bot.c` | a program that plays | `0xC5` |
| `flow.h`, `flow.c` | the run through the levels | `0xC7` |
| `intro.h`, `intro.c` | the typed story | `0xC8` |
| `menu.h`, `menu.c` | moving through and drawing menus | `0xC8`, `0xC9` |
| `settings.h`, `settings.c` | the options and their file | `0xCA` |
| `binds.h`, `binds.c` | the keys and their file | `0xCB` |
| `codec.h`, `codec.c` | numbers to bytes and back, checksum | `0xCC` |
| `savegame.h`, `savegame.c` | the whole game as a file | `0xCC` |
| `ending.h`, `ending.c` | results of a level and of the run | `0xCD` |
| `shell.h`, `shell.c` | the table of all menus | `0xCE` |
| `main.c` | calls `game_run` | `0xC0` |
| `game.h` | names `game_run` | `0xC0` |
| `game.c` | the game loop with all screens | `0xCE` |

```c
// tests/milestone_test.c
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
```

## Build and run

```sh
make        # builds kengine
make run    # starts it
make test   # runs the tests, no window
```

Now play it yourself, from the title to the end. Change a key, lower the volume, save in the middle of a level, close the program and go on.

The pictures are drawn by Lua scripts inside Aseprite (see `0xC3`), the maps are carved by a script and open in Tiled, and the sounds are synthesized with sox.

## Line by line

### milestone_test.c

- `SAVE_AT` is 701 and not 700. Many things in the simulation happen at round numbers: the walking field is new every 15 steps, and the bot thinks again every 10. A save at a round step could hide a mistake.
- `DOWN`, `ENTER` and `BACK` are the three presses the test needs. The five variables below them are the ones `game.c` has, plus the bot.
- `enter_level` loads the current level, gives it a fresh bot and goes to the game.
- `load_game` reads the file. The bot starts new, with all zeros. Its flag `ready` is false, so it first searches its ways. An earlier version of the bot had no such flag. Started at step 701, it took its empty map for a finished one and searched forever. We found that mistake while testing this very step.
- `obey` does what a command says.
- `press` gives one key to the shell and obeys the answer.
- `choose` finds a row by its text. It goes down until the text fits, then presses `Enter`, and checks the screen that follows. So the test reads like the steps above, and it does not break when a row moves.
- `read_story` counts the presses until the story ends: 6, as in `0xC8`.
- `play` lets the bot play up to a step or to the end of the level. The step limit of 36,000 is ten minutes of game time. A bot that is stuck fails the test; it does not run forever.
- `save_and_leave` follows step 4 and then fills run and level with zeros.
- `save_and_load` remembers the position, saves, loads, and compares. It also checks the step number, the level, and that the carried player came back.
- `lose_once` uses `player_hurt` with 10,000 damage, more than any armor can stop. After "Try again" the step number is 0, and bullets and health are those from the end of level two.
- `finish_level` plays to the exit, counts the level and prints one line.
- `next_level` goes on from the results. The numbers 1 and 2 are the second and the third level.
- `begin_run` covers steps 1 to 3, `end_run` step 9. `end_run` also checks that no game waits behind the title.
- `main` tells the story in order.

## Under the hood

How long does an evening take? The bot plays 6 minutes and 37 seconds of game time. That is 23,826 steps, without the lost attempt in level three. The test needs 0.13 seconds for it on our computer, because nothing is drawn and nobody waits for the next frame. That is the reward for keeping the simulation away from the window since `0xC1`.

Compare the results with `0xCD`: the same 6:37 and the same score of 26,175. There nobody saved, loaded or lost. Here the game was erased and loaded, one level was started twice, and still every number came out equal. That is no accident. A level is loaded with the same seed every time, the save holds everything the next step reads, and the bot decides only from what it sees in the game.

The test runs one path. Normal difficulty, one save, one defeat. It does not try easy or hard, a full disk, or a player who does strange things. A test shows that this path works. It does not show that there are no mistakes. The lessons from `0xD8` on collect ways to look for the others.

## Testing

`make test` prints:

```text
1 The Gatehouse   0:28  kills 8 of 8  health 100
2 The Cisterns    0:52  kills 13 of 13  health 100
3 The Foundry     1:04  kills 16 of 16  health 85
4 The Archive     1:33  kills 16 of 16  health 100
5 The Pit         1:53  kills 20 of 20  health 90
6 The Warden      0:43  kills 4 of 4  health 87
run 6:37  score 26175  rank Keeper
milestone: title, six levels, save, load, defeat, ending: ok
```

Does it find mistakes between parts? We made the save file forget the number of the level. The shell worked and so did the simulation, but the walk through the game stopped at "Load game":

```text
Assertion failed: (save_read(PATH, &flow, &sim)), function load_game
```

The file starts one field too early, so everything behind it is shifted, and the reader refuses it.

## Common mistakes

- **Only testing parts.** Two correct parts can still misunderstand each other.
- **Comparing with the old game still in memory.** Erase it before you load.
- **A test without a limit.** A bot that is stuck would let the test run all night.
- **A large stand-in.** Then you test the stand-in and not the game.
- **Believing the bot.** It finishes the levels, but it cannot tell you whether they are fun.

## Checkpoint

You are done when

- `make test` prints the lines above,
- you have played from the title to the ending yourself,
- a saved game goes on after closing the program,
- you can name one mistake this test cannot find.

## Exercises

1. Let the test play on hard. Which line changes? Run it: does the bot still win?
2. Save in level five instead of level two. What must be changed in `save_and_load`?
3. Name two mistakes in `game.c` that this test would not notice.
4. Add a second evening in which the player gives up: pause, "Leave game", "New game". Check that the run starts with 50 bullets again.

## Answers

1. `choose("Normal", ...)` becomes `choose("Hard", ...)`. The bot still wins: on our computer in 6:42, with rank Keeper. If it were beaten, the assertion in `finish_level` would stop the test.
2. In `next_level` use `level == 4`, and in `save_and_load` expect `flow.level == 4`. Check that the bot is still in the level at step 701.
3. For example: the screen is drawn in the wrong order, the volume is not used, or the mouse stays visible while playing.
4. After `enter_level` go to `SCR_PAUSE`, choose the rows, read the story and check `sim.player.ammo[AMMO_BULLETS] == 50` and `flow.level == 0`.

## What you learned

- A milestone is a question: do all parts work together?
- An end-to-end test finds mistakes between parts.
- What a test replaces, it does not test.
- A simulation without a window can play a whole evening in less than a second.

## Next

The game is complete. Is it also fair? The next part measures and tunes it, starting with [0xD0 - Weapon Balance](chapter-0xD0-weapon-balance.md).
