# Lesson 0xC8 - Intro Screen

> **Before you start:** [Lesson 0xC7 - Campaign Flow](chapter-0xC7-campaign-flow.md)
>
> **Goal:** the game starts with a story. Its letters appear one after the other, like on an old typewriter, and then the first level begins. By the end you will be able to turn a clock into a number of letters, make one key do two jobs, and explain why the story is tested against the game.
>
> **Files:** [`lessons/0xC8-intro-screen/`](../lessons/0xC8-intro-screen/)

Controls: story: `Enter` shows the whole page, `Enter` again turns it. Game: `W` `A` `S` `D` walk, mouse or arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon. `Escape` closes the program.

## What you need

- Lesson `0xC7` finished: the campaign runs from level to level
- `make`, clang and raylib, as in every lesson
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| page | one sentence of the story, alone on the screen |
| typewriter effect | text that appears letter by letter |
| state | the numbers a part of the program remembers between two frames |
| screen | what the player sees at one moment: the story, the game or the results |
| clamp | to cut a number off at a limit |

## A clock decides how many letters you see

We do not store "12 letters are visible". We store something smaller: how long the page has been on the screen, in seconds. The number of letters follows from it:

```text
letters = seconds x 40
```

The first page is "The keep has been silent for ten years." It has 39 letters, counting spaces and the period.

| Seconds | Seconds x 40 | Letters shown |
| --- | --- | --- |
| 0.00 | 0 | 0 |
| 0.25 | 10 | 10 |
| 0.50 | 20 | 20 |
| 1.00 | 40 | 39, there are no more |
| 500.00 | 20,000 | 39 |

The page is complete after 39 / 40 = 0.975 seconds. The last two rows show the clamp: never more letters than the page has.

At 60 frames per second one frame adds 1/60 second, which is worth 0.67 letters. So some frames add a letter and some add none. On a slow computer with 30 frames per second each frame adds 1.33 letters. After half a second both computers show 20 letters. That is why we count seconds and not frames.

## One key, two jobs

Some players read slowly, some want to start. `Enter` serves both:

| The page is | What Enter does |
| --- | --- |
| still typing | shows the rest at once |
| complete | turns the page |

A player in a hurry presses six times: two presses for each of three pages. A patient player waits for each page and presses three times. Nobody loses a sentence by pressing one time too early. That is the reason for the first job.

How do we "show the rest at once"? We set the clock to 1,000 seconds. 1,000 x 40 = 40,000 letters, and the clamp cuts that to 39. No second variable such as "is complete" is needed, so no second variable can be wrong.

## The program has screens now

Until now the program was the game. Now it is one of five things at a time: the story, the game, the results of a level, the page after a defeat, or the results of the run. An `enum` gives them names, and one variable says which one is current:

```text
ON_INTRO --Enter, last page--> ON_PLAY --exit--> ON_TALLY --Enter--> ON_PLAY ...
                                  |                                     |
                              no health                         exit of level six
                                  v                                     v
                               ON_DEAD --Enter--> ON_PLAY            ON_END --Enter--> ON_INTRO
```

Each frame asks the variable twice: once to update and once to draw. The next lessons add screens to this list.

## A story must tell the truth

The third page says: "You carry one pistol and fifty bullets. Go in." These numbers also live in `player.c`. If somebody changes the start to 40 bullets, the story becomes wrong, and no compiler notices. So the test starts a real level and counts: one pistol, no other weapon, 50 bullets.

## The code

```text
src/
  intro.h, intro.c   <- new: the story
  menu.h, menu.c     <- new: text in the middle, menu rows
  game.c             <- changed: five screens
tests/
  intro_test.c       <- new
```

`menu.c` arrives here because the story needs `menu_note`. The rest of it, titles and rows, is the subject of `0xC9`.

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
| `main.c` | calls `game_run` | `0xC0` |
| `game.h` | names `game_run` | `0xC0` |

```c
// src/intro.h
#ifndef INTRO_H
#define INTRO_H

#include <stdbool.h>

/**
 * @brief Text that appears letter by letter
 */
typedef struct {
  int page;   // Current page.
  float time; // Seconds on this page.
} intro_t;

/**
 * @brief Advance the text
 *
 * The first press shows the whole page, the second one turns it.
 *
 * @param t text state, all zero at the start
 * @param press true on the frame a key went down
 * @param dt seconds since the last frame
 * @return true after the last page
 */
bool intro_tick(intro_t *t, bool press, float dt);

/**
 * @brief Letters visible on the current page
 *
 * @param t text state
 * @return number of letters
 */
int intro_letters(const intro_t *t);

/**
 * @brief Draw the current page
 *
 * @param t text state
 * @return none
 */
void intro_draw(const intro_t *t);

#endif // INTRO_H
```

```c
// src/intro.c
#include "intro.h"
#include "menu.h"
#include "raylib.h"
#include <string.h>

// Letters per second.
#define SPEED 40.0f
// Number of pages.
#define PAGES 3
// A time long enough for every page, in seconds.
#define LONG_AGO 1000.0f

// The story.
static const char *const TEXT[PAGES] = {
    "The keep has been silent for ten years.",
    "Last night its lamps were lit again.",
    "You carry one pistol and fifty bullets. Go in."};

int intro_letters(const intro_t *t) {
  int all = t->page < PAGES ? (int)strlen(TEXT[t->page]) : 0;
  int now = (int)(t->time * SPEED);
  return now < all ? now : all;
}

/**
 * @brief Show the whole page, or turn it when it is already whole
 *
 * @param t text state before the end
 * @return none
 */
static void turn_page(intro_t *t) {
  bool full = intro_letters(t) == (int)strlen(TEXT[t->page]);
  t->page += full ? 1 : 0;
  t->time = full ? 0.0f : LONG_AGO;
}

bool intro_tick(intro_t *t, bool press, float dt) {
  t->time += dt;
  if (press && t->page < PAGES)
    turn_page(t);
  return t->page >= PAGES;
}

void intro_draw(const intro_t *t) {
  if (t->page >= PAGES)
    return;
  menu_note(0.45f, TextSubtext(TEXT[t->page], 0, intro_letters(t)));
  menu_note(0.9f, "Enter");
}
```

```c
// src/menu.h
#ifndef MENU_H
#define MENU_H

/**
 * @brief Move the pick, going from the last row to the first and back
 *
 * @param pick current row
 * @param count number of rows
 * @param step 1 down, -1 up, 0 stay
 * @return new row
 */
int menu_move(int pick, int count, int step);

/**
 * @brief Draw a title over a dark screen
 *
 * @param title text
 * @return none
 */
void menu_title(const char *title);

/**
 * @brief Draw one row of a menu
 *
 * @param row row number from 0
 * @param text text on the left
 * @param value text on the right, may be empty
 * @param picked true for the current row
 * @return none
 */
void menu_row(int row, const char *text, const char *value, int picked);

/**
 * @brief Draw a line of small text in the middle
 *
 * @param at height on the screen, 0 to 1
 * @param text text
 * @return none
 */
void menu_note(float at, const char *text);

#endif // MENU_H
```

```c
// src/menu.c
#include "menu.h"
#include "raylib.h"

// Window height the sizes below are made for.
#define BASE_HEIGHT 720.0f

int menu_move(int pick, int count, int step) {
  return count <= 0 ? 0 : (pick + step + count) % count;
}

/**
 * @brief A size in pixels for the current window
 *
 * @param size size in a window 720 pixels high
 * @return pixels
 */
static int px(float size) {
  return (int)(size * (float)GetScreenHeight() / BASE_HEIGHT);
}

/**
 * @brief Draw text in the middle of the screen
 *
 * @param text text
 * @param y pixels from the top
 * @param size letter height in pixels
 * @param c color
 * @return none
 */
static void centered(const char *text, int y, int size, Color c) {
  DrawText(text, (GetScreenWidth() - MeasureText(text, size)) / 2, y, size, c);
}

void menu_title(const char *title) {
  DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.75f));
  centered(title, px(90), px(64), GOLD);
}

void menu_row(int row, const char *text, const char *value, int picked) {
  int y = px(220.0f + (float)row * 44.0f);
  int left = GetScreenWidth() / 2 - px(230);
  Color c = picked ? RAYWHITE : GRAY;
  DrawText(picked ? ">" : "", left - px(34), y, px(30), GOLD);
  DrawText(text, left, y, px(30), c);
  DrawText(value, left + px(320), y, px(30), c);
}

void menu_note(float at, const char *text) {
  centered(text, (int)(at * (float)GetScreenHeight()), px(24), LIGHTGRAY);
}
```

```c
// src/game.c
#include "game.h"
#include "audio.h"
#include "flow.h"
#include "hud.h"
#include "intro.h"
#include "menu.h"
#include "raymath.h"
#include "sprites.h"
#include "ticker.h"
#include "view.h"
#include "world.h"

// Window size at the start.
#define WIDTH 1280
#define HEIGHT 720
// Most steps in one frame, so a long pause does not freeze the game.
#define MAX_TICKS 5
// Difficulty: 0 easy, 1 normal, 2 hard.
#define SKILL 1
// Sound volume, 0 to 10.
#define VOLUME 7
// View angle in degrees.
#define VIEW_ANGLE 70.0f
// Radians per mouse pixel.
#define MOUSE_SPEED 0.0024f
// Turning speed with keys, in radians per second.
#define KEY_TURN 2.7f

/**
 * @brief Screens
 */
typedef enum {
  ON_INTRO, // Story.
  ON_PLAY,  // The game.
  ON_TALLY, // Results of a level.
  ON_DEAD,  // The player lost.
  ON_END,   // Results of the run.
} screen_t;

// Level in play.
static sim_t sim;
// Run through the campaign.
static flow_t flow;
// Current screen.
static screen_t screen;
// Story.
static intro_t intro;
// Fixed steps.
static ticker_t ticker;
// Input collected since the last step.
static cmd_t pending;
// Eyes one step earlier.
static Vector3 last_eye;
// False after the player chose to quit.
static bool running;

/**
 * @brief Show the game with a clean clock and no old input
 *
 * @param none
 * @return none
 */
static void resume(void) {
  ticker_init(&ticker, SIM_DT);
  pending = (cmd_t){0}, last_eye = sim_eye(&sim);
  screen = ON_PLAY;
}

/**
 * @brief Load the current level of the run and play it
 *
 * @param none
 * @return none
 */
static void enter_level(void) {
  running = flow_enter(&flow, &sim);
  resume();
}

/**
 * @brief Start a new run with the story
 *
 * @param none
 * @return none
 */
static void new_game(void) {
  flow_new(&flow, SKILL), intro = (intro_t){0};
  screen = ON_INTRO;
}

/**
 * @brief Difference of two keys as a number
 *
 * @param plus raylib key that counts as 1
 * @param minus raylib key that counts as -1
 * @return -1, 0 or 1
 */
static float axis(int plus, int minus) {
  return (float)(IsKeyDown(plus) - IsKeyDown(minus));
}

/**
 * @brief Number key pressed on this frame
 *
 * @param none
 * @return weapon number from 1, 0 for none
 */
static int weapon_key(void) {
  for (int i = 0; i < WEAPON_COUNT; ++i)
    if (IsKeyPressed(KEY_ONE + i))
      return i + 1;
  return 0;
}

/**
 * @brief Turn the keys and the mouse into one command
 *
 * @param none
 * @return command, with use and weapon only on the frame the key went down
 */
static cmd_t read_keys(void) {
  Vector2 m = Vector2Scale(GetMouseDelta(), MOUSE_SPEED);
  cmd_t c = {.weapon = weapon_key(), .use = IsKeyPressed(KEY_E)};
  c.forward = axis(KEY_W, KEY_S), c.strafe = axis(KEY_D, KEY_A), c.tilt = -m.y;
  c.turn = axis(KEY_RIGHT, KEY_LEFT) * KEY_TURN * GetFrameTime() + m.x;
  return c.fire = IsKeyDown(KEY_LEFT_CONTROL) || IsMouseButtonDown(0), c;
}

/**
 * @brief Add the input of one frame to what the next step will get
 *
 * @param none
 * @return none
 */
static void collect_input(void) {
  cmd_t c = read_keys();
  c.turn += pending.turn, c.tilt += pending.tilt;
  c.use = c.use || pending.use;
  c.weapon = c.weapon != 0 ? c.weapon : pending.weapon;
  pending = c;
}

/**
 * @brief Run one simulation step
 *
 * @param none
 * @return none
 */
static void step(void) {
  last_eye = sim_eye(&sim);
  sim_tick(&sim, &pending);
  audio_events(sim.events, sim.player.weapon);
  pending.turn = pending.tilt = 0.0f;
  pending.use = false, pending.weapon = 0;
}

/**
 * @brief Open the results when the level is won or lost
 *
 * @param none
 * @return none
 */
static void check_end(void) {
  if (sim.status == SIM_DEAD)
    screen = ON_DEAD;
  if (sim.status == SIM_DONE)
    screen = flow_finish(&flow, &sim) ? ON_TALLY : ON_END;
}

/**
 * @brief Update the running game
 *
 * @param none
 * @return none
 */
static void update_play(void) {
  collect_input();
  for (int n = ticker_update(&ticker, GetFrameTime(), MAX_TICKS); n > 0; --n)
    step();
  check_end();
}

/**
 * @brief Update the screens that wait for Enter
 *
 * @param none
 * @return none
 */
static void update_pages(void) {
  bool next = IsKeyPressed(KEY_ENTER);
  if (screen == ON_INTRO)
    next = intro_tick(&intro, next, GetFrameTime());
  if (next)
    screen == ON_END ? new_game() : enter_level();
}

/**
 * @brief Update the current screen
 *
 * @param none
 * @return none
 */
static void update(void) { screen == ON_PLAY ? update_play() : update_pages(); }

/**
 * @brief Large text of the results
 *
 * @param none
 * @return text
 */
static const char *headline(void) {
  if (screen == ON_DEAD)
    return "You died";
  if (screen == ON_END)
    return "The keep is dark again";
  return CAMPAIGN[flow.level - 1].name;
}

/**
 * @brief Draw the results in two lines
 *
 * @param none
 * @return none
 */
static void draw_page(void) {
  const tally_t *t = screen == ON_END ? &flow.total : &sim.tally;
  menu_title(headline());
  menu_note(0.45f, TextFormat("Kills: %d of %d", t->kills, t->enemies));
  menu_note(0.9f, "Enter");
}

/**
 * @brief Draw the level, also behind the menus
 *
 * @param none
 * @return none
 */
static void draw_game(void) {
  float alpha = screen == ON_PLAY ? ticker_alpha(&ticker) : 1.0f;
  if (screen == ON_PLAY || screen == ON_DEAD)
    view_draw(&sim, view_camera(&sim, last_eye, alpha, VIEW_ANGLE));
}

/**
 * @brief Draw the menu, story or results of the current screen
 *
 * @param none
 * @return none
 */
static void draw_screen(void) {
  if (screen == ON_INTRO)
    intro_draw(&intro);
  if (screen > ON_PLAY)
    draw_page();
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(BLACK);
  draw_game();
  draw_screen();
  EndDrawing();
}

/**
 * @brief Hide the mouse while playing and show it in menus
 *
 * @param none
 * @return none
 */
static void update_cursor(void) {
  bool play = screen == ON_PLAY;
  if (play && !IsCursorHidden())
    DisableCursor();
  if (!play && IsCursorHidden())
    EnableCursor();
}

/**
 * @brief Open the window and load everything
 *
 * @param none
 * @return true when every file was found
 */
static bool start(void) {
  SetConfigFlags(FLAG_VSYNC_HINT);
  InitWindow(WIDTH, HEIGHT, "kENGINE");
  bool ok = audio_load();
  ok = world_load() && ok, ok = sprites_load() && ok, ok = hud_load() && ok;
  return audio_volume(VOLUME), ok;
}

/**
 * @brief Free everything and close the window
 *
 * @param none
 * @return none
 */
static void stop(void) {
  hud_unload(), sprites_unload(), world_unload(), audio_unload();
  CloseWindow();
}

int game_run(void) {
  bool ok = running = start();
  new_game();
  while (running && !WindowShouldClose())
    update(), update_cursor(), draw();
  stop();
  return ok ? 0 : 1;
}
```

## Build and run

```sh
make        # builds kengine
make run    # starts it
make test   # runs the tests, no window
```

The story appears on a black screen. Press `Enter` early once and watch the sentence jump to its end. After three pages you stand in the Gatehouse.

The pictures are drawn by Lua scripts inside Aseprite (see `0xC3`), the maps are carved by a script and open in Tiled, and the sounds are synthesized with sox.

## Line by line

### intro.c

- `SPEED` is 40 letters per second. `PAGES` is 3. `LONG_AGO` is the large clock value from above.
- `TEXT` holds the sentences. `const` stands twice: the letters never change, and the list never points to other sentences.
- `intro_letters` first finds the length of the page, `all`. After the last page there is no text, so `all` is 0; without that check we would read `TEXT[3]`, which does not exist. Then `(int)(time * SPEED)` cuts the fraction: 0.49 s x 40 = 19.6 gives 19. The smaller of the two numbers is returned.
- `turn_page` asks whether every letter is visible. If yes, the page number grows by 1 and the clock goes back to 0. If no, the page stays and the clock jumps to 1,000. The two lines with `?` say exactly that.
- `intro_tick` adds the frame time, handles a press, and answers "is the story over?". The check `t->page < PAGES` protects `turn_page` from a press after the end.
- `intro_draw` asks raylib's `TextSubtext` for the first letters of the sentence and draws them at 45 percent of the height. The word "Enter" stands at 90 percent.

### menu.c

- `px` turns a size made for a window 720 pixels high into the current window. `px(24)` is 24 in our start window. In a window of 1,440 pixels it is 24 x 1440 / 720 = 48. The text grows with the window.
- `centered` measures the text. A sentence 400 pixels wide in a window of 1,280 starts at (1280 - 400) / 2 = 440. While letters appear, the width grows, so the sentence spreads from the middle to both sides.
- `menu_note` draws one centered line. The height is a part of the window: 0.45 x 720 = pixel 324.
- `menu_title` darkens the whole window with black at 75 percent and writes a large golden title. The results use it.
- `menu_move` and `menu_row` wait for the next lesson.

### game.c

- `resume` starts the game with a clean clock, no old input, and the eyes where the player stands.
- `enter_level` loads the current level of the run. If the file is missing, `running` becomes false and the program ends.
- `new_game` starts a run on normal difficulty and puts the story back to page 0. `(intro_t){0}` means "every field zero".
- `axis` makes one number from two keys: right is 1, left is -1, both together are 0.
- `weapon_key` looks for the keys `1` to `4` and gives 1 to 4, or 0 for none.
- `read_keys` builds one command. A mouse movement of 100 pixels turns 100 x 0.0024 = 0.24 radians, about 14 degrees. Holding an arrow key turns 2.7 radians per second, about 155 degrees.
- `collect_input` adds turns until the next step takes them. A frame can be shorter than a step; without the sum, small mouse movements would get lost. `use` and `weapon` are kept for the same reason.
- `step` remembers the old eyes, runs one step of the simulation, plays its sounds and clears what was used up. Walking and firing are not cleared, because a held key is read again in every frame.
- `check_end` opens the page after a defeat, or counts the level with `flow_finish`. Its answer says whether another level follows.
- `update_play` collects input, runs as many steps as time has passed, and checks for the end. At most 5 steps run in one frame.
- `update_pages` serves every screen that waits for `Enter`. For the story, "next" means that the last page was turned.
- `update` chooses between the game and the pages.
- `headline` and `draw_page` write the result: the level name, and kills such as "Kills: 8 of 8". At the end of the run they show the totals.
- `draw_game` draws the level while playing and behind the page after a defeat. `alpha` places the camera between the last two steps.
- `draw_screen` draws the story or the results over it. The order in the `enum` helps: everything after `ON_PLAY` is a result.
- `draw` clears the picture and draws both layers. `update_cursor` hides the mouse only while playing.
- `start` opens the window and loads sounds and pictures. `... && ok` keeps an earlier failure: once false, `ok` stays false. `stop` frees everything in reverse order.
- `game_run` repeats update, cursor and draw until the window closes.

## Under the hood

`TextSubtext` does not cut the original sentence. It copies the first letters into a buffer inside raylib and puts a zero byte behind them, because C text ends at a zero byte. So a new small text is made in every frame. For 46 letters that costs nothing you could measure on the screen.

`(int)` cuts toward zero. If we rounded to the nearest number, the first letter would appear after 0.0125 seconds and not after 0.025. Nobody would see the difference, but the table above would be wrong. When a chapter prints numbers, the rule behind them matters.

The whole story state is 8 bytes: one `int` and one `float`. Everything else, the number of letters and the text on the screen, is computed from them. State that can be computed should not be stored: two copies of one truth can disagree.

## Testing

`make test` prints:

```text
intro: 3 pages, 40 letters per second, 50 bullets: ok
```

The tests check the table above, one whole minute without a press (the page stays), the two jobs of `Enter`, six quick presses, presses after the end, and the promise about the pistol and the bullets.

Does the test notice a mistake? We tried. With `bool full = true;` in `turn_page` the first press turns the page at once. The test stopped with:

```text
Assertion failed: (t.page == 0 && intro_letters(&t) == 39), function test_two_presses
```

The real program was also run in a hidden window with the bot at the controls: story, all six levels, the results, and the story again.

## Common mistakes

- **Counting frames.** One letter per frame is 60 letters per second here and 30 on a slower computer.
- **Reading past the last page.** `TEXT[3]` is outside the array. Check the page number before you use it.
- **Turning the page on the first press.** Readers lose half a sentence and cannot go back.
- **Forgetting to reset the clock.** Without `time = 0` the next page is complete at once.
- **Changing the start of the game and not the story.** The test tells you.

## Checkpoint

You are done when

- the letters appear one by one and `Enter` completes the page,
- after the third page the Gatehouse starts,
- `make test` prints the line above,
- you can say how many letters are visible after 0.3 seconds (12).

## Exercises

1. Make the story twice as fast. Which tests fail, and why is that good?
2. Add a fourth page. What else must change besides the text?
3. How long does the shortest way through the story take for a patient player who never presses early? Page two has 36 letters, page three has 46.
4. Let the space bar work like `Enter` in the story.

## Answers

1. Set `SPEED` to 80. `test_typing` fails because it states 40 letters per second. A failing test asks: did you mean that? You did, so you change the test, too.
2. `PAGES` becomes 4, and the test for the end needs eight presses. If you forget `PAGES`, the compiler complains about too many entries.
3. 39/40 + 36/40 + 46/40 = 121/40, a little more than 3 seconds, plus the time the player needs to press.
4. In `update_pages`: `bool next = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE);`. Then the results react to it as well. If you do not want that, check the screen.

## What you learned

- A clock and a speed are enough for the typewriter effect.
- A limit can replace a second variable.
- One variable with the current screen decides what a frame updates and draws.
- Text makes promises about the game, and a test can keep them.

## Next

The program starts a run at once and offers no choice. The next lesson adds a menu: [0xC9 - Title Menu](chapter-0xC9-title-menu.md).
