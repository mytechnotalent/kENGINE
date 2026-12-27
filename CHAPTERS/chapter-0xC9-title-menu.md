# Lesson 0xC9 - Title Menu

> **Before you start:** [Lesson 0xC8 - Intro Screen](chapter-0xC8-intro-screen.md)
>
> **Goal:** the program opens with a title and two rows, "New game" and "Quit". `Escape` stops a running level and shows the same menu over it. By the end you will be able to move a pick through a list in both directions with one line of arithmetic, and draw rows that fit every window size.
>
> **Files:** [`lessons/0xC9-title-menu/`](../lessons/0xC9-title-menu/)

Controls: menu: `Up` and `Down` move, `Enter` chooses, `Escape` goes back to a waiting level. Game: as in `0xC8`, and `Escape` opens the menu. The window's close button works everywhere.

## What you need

- Lesson `0xC8` finished: the story and the five screens
- The remainder operator `%`: 7 % 5 is 2, because 7 = 1 x 5 + 2
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| menu | a list of rows from which the player chooses one |
| row | one line of a menu |
| pick | the number of the current row, counted from 0 |
| wrap around | to go from the last row to the first, or from the first to the last |
| overlay | a dark, half-transparent layer drawn over the game |

## A menu is one number

The menu on the screen looks like a thing with rows, colors and an arrow. For the program it is one number: which row is picked. Rows are counted from 0, so a menu of five rows has the picks 0, 1, 2, 3 and 4.

Moving down adds 1, moving up subtracts 1. What happens at the ends? We want the menu to wrap around: down from the last row leads to the first. For that we use the remainder:

```text
new pick = (pick + step + count) % count
```

| Pick | Key | Calculation with 5 rows | New pick |
| --- | --- | --- | --- |
| 1 | down | (1 + 1 + 5) % 5 = 7 % 5 | 2 |
| 4 | down | (4 + 1 + 5) % 5 = 10 % 5 | 0 |
| 0 | up | (0 - 1 + 5) % 5 = 4 % 5 | 4 |
| 3 | none | (3 + 0 + 5) % 5 = 8 % 5 | 3 |

Why do we add `count`? Look at the third row without it: (0 - 1) % 5. In C that is -1, not 4. The remainder of a negative number is negative or zero. Row -1 does not exist, and an array read at place -1 gives garbage. Adding one full round before the division keeps the number positive and does not change the result.

## Rows that fit every window

The rows are planned for a window 720 pixels high. Row 0 stands at 220, and every next row stands 44 lower:

```text
y = 220 + row x 44
```

Row 1 is at 264. In a window 1,080 pixels high everything is 1.5 times larger, so row 1 is at 396. The function `px` from the last lesson does this conversion.

Each row has two columns. The text starts 230 pixels left of the middle, and the value 320 pixels farther right. In our 1,280 pixel window the middle is 640, so the text starts at 410 and the value at 730. This menu has no values yet; the options in the next lesson need them.

The picked row is white with a golden arrow, the others are gray. Two signs are better than one: a player who sees colors differently still sees the arrow.

## The level waits behind the menu

When you press `Escape`, the level must stop and wait. We do not have to do anything special for that. The simulation only moves when `step` calls it, and `step` is only called by `update_play`. While the title is current, nobody calls it. All of the level still lies in the variable `sim`, untouched.

One new variable is needed: `playing`. It says whether a level waits behind the menu. It decides two things: whether the level is drawn behind the rows, and whether `Escape` in the menu has a level to go back to.

| Moment | playing |
| --- | --- |
| program start | false |
| level entered or resumed | true |
| menu opened with Escape | true, it waits |
| level won or lost | false |
| new game chosen | false until the story ends |

"New game" gives up the waiting level. There is no way to keep it yet. Saving comes in `0xCC`.

## The code

```text
src/
  menu.h, menu.c     <- from 0xC8, now all of it is used
  game.c             <- changed: the title screen
tests/
  menu_test.c        <- new
```

`menu.h` and `menu.c` are the same files as in `0xC8`. They are shown again because this lesson explains their second half.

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
| `main.c` | calls `game_run` | `0xC0` |
| `game.h` | names `game_run` | `0xC0` |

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
  ON_TITLE, // First menu.
  ON_INTRO, // Story.
  ON_PLAY,  // The game.
  ON_TALLY, // Results of a level.
  ON_DEAD,  // The player lost.
  ON_END,   // Results of the run.
} screen_t;

// Rows of the title menu.
enum { ROW_NEW, ROW_QUIT, TITLE_ROWS };
// Texts of these rows.
static const char *const TITLE_TEXT[TITLE_ROWS] = {"New game", "Quit"};

// Level in play.
static sim_t sim;
// Run through the campaign.
static flow_t flow;
// Current screen.
static screen_t screen;
// Current row of a menu.
static int pick;
// True while a level waits behind the menus.
static bool playing;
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
 * @brief Go to a screen and pick its first row
 *
 * @param to screen
 * @return none
 */
static void open_screen(screen_t to) { screen = to, pick = 0; }

/**
 * @brief Show the game with a clean clock and no old input
 *
 * @param none
 * @return none
 */
static void resume(void) {
  ticker_init(&ticker, SIM_DT);
  pending = (cmd_t){0}, last_eye = sim_eye(&sim);
  open_screen(ON_PLAY), playing = true;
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
  open_screen(ON_INTRO), playing = false;
}

/**
 * @brief Whether a menu key went down on this frame, with a click
 *
 * @param key raylib key
 * @return 1 or 0
 */
static int pressed(int key) {
  bool down = IsKeyPressed(key);
  if (down)
    audio_click();
  return down;
}

/**
 * @brief Do what the picked row of the title menu says
 *
 * @param none
 * @return none
 */
static void choose_title(void) {
  running = pick != ROW_QUIT;
  if (pick == ROW_NEW)
    new_game();
}

/**
 * @brief Update the title menu, where Escape goes back to a waiting level
 *
 * @param none
 * @return none
 */
static void update_title(void) {
  pick = menu_move(pick, TITLE_ROWS, pressed(KEY_DOWN) - pressed(KEY_UP));
  if (pressed(KEY_ENTER))
    choose_title();
  else if (pressed(KEY_ESCAPE) && playing)
    resume();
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
  if (sim.status == SIM_PLAYING)
    return;
  playing = false, screen = ON_DEAD;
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
  if (IsKeyPressed(KEY_ESCAPE) || !IsWindowFocused())
    open_screen(ON_TITLE);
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
    screen == ON_END ? open_screen(ON_TITLE) : enter_level();
}

/**
 * @brief Update the current screen
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (screen == ON_TITLE)
    update_title();
  else
    screen == ON_PLAY ? update_play() : update_pages();
}

/**
 * @brief Draw the title menu
 *
 * @param none
 * @return none
 */
static void draw_title(void) {
  menu_title("kENGINE");
  for (int i = 0; i < TITLE_ROWS; ++i)
    menu_row(i, TITLE_TEXT[i], "", i == pick);
}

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
  if (playing || screen == ON_DEAD)
    view_draw(&sim, view_camera(&sim, last_eye, alpha, VIEW_ANGLE));
}

/**
 * @brief Draw the menu, story or results of the current screen
 *
 * @param none
 * @return none
 */
static void draw_screen(void) {
  if (screen == ON_TITLE)
    draw_title();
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
  InitWindow(WIDTH, HEIGHT, "kENGINE"), SetExitKey(KEY_NULL);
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
  open_screen(ON_TITLE);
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

Press `Up` on the first row: the arrow jumps to "Quit". Start a game, press `Escape` in the middle of a fight, count to ten, and press `Escape` again. The enemies stand where they stood.

The pictures are drawn by Lua scripts inside Aseprite (see `0xC3`), the maps are carved by a script and open in Tiled, and the sounds are synthesized with sox.

## Line by line

### menu.c

- `menu_move` is the formula from above. The part before it, `count <= 0 ? 0`, protects against an empty menu: a remainder with 0 is a division by zero, and the program would stop.
- `px`, `centered` and `menu_note` were explained in `0xC8`.
- `menu_title` covers the window with black at 75 percent strength. The level behind shines through with the remaining 25 percent. That is the overlay. Then it writes the title at height 90 with letters 64 pixels high.
- `menu_row` computes the height `y` and the left edge, and chooses white or gray. It calls `DrawText` three times: for the arrow, the text and the value. For a row that is not picked, the arrow is the empty text `""`, and drawing an empty text draws nothing.

### game.c, what is new

- `ROW_NEW`, `ROW_QUIT` and `TITLE_ROWS` come from an `enum` without a name. It counts for us: 0, 1, 2. So the last name is always the number of rows.
- `TITLE_TEXT` holds the texts in the same order.
- `open_screen` changes the screen and puts the pick on row 0. Without that, a pick of 4 could survive in a menu with two rows.
- `pressed` asks for a key and plays a click when it went down. It returns 1 or 0, so we can calculate with it: `pressed(KEY_DOWN) - pressed(KEY_UP)` is 1, -1 or 0. Both keys in the same frame give 0, and the pick stays.
- `choose_title` does what the row says. "Quit" makes `running` false, and the loop in `game_run` ends. The window is not closed in the middle of a frame.
- `update_title` moves the pick, then looks for `Enter`, then for `Escape`. `Escape` calls `resume` only when a level waits. On the first title there is nothing to go back to, and the key only clicks.
- `draw_title` draws the title and one row after the other. `i == pick` is true for one of them.

### game.c, what changed

- `resume` sets `playing` to true. It also starts a new clock and clears old input. So a mouse movement made before the pause does not turn the player after it.
- `new_game` sets `playing` to false, because the story is not a level.
- `check_end` returns early while the level goes on. When it is over, `playing` becomes false, and the screen becomes a page of results.
- `update_play` opens the title when `Escape` goes down, and also when the window loses the focus, that is, when another program comes to the front. Enemies should not shoot at somebody who is reading a message.
- `update_pages` goes to the title after the end of the run, not to the story.
- `update` and `draw_screen` have one more case each.
- `draw_game` asks for `playing`, so the waiting level is drawn behind the menu.
- `start` calls `SetExitKey(KEY_NULL)`. raylib closes the window on `Escape` unless we say no. Now `Escape` belongs to us.

All other functions are the ones from `0xC8`.

## Under the hood

Why is (0 - 1) % 5 equal to -1 in C? The language says that a division cuts toward zero: -1 / 5 is 0. And it promises that (a / b) x b + a % b gives a again. With a = -1 and b = 5: 0 x 5 + r = -1, so r must be -1. Python cuts downward and gives 4. When you copy a formula from one language to another, check negative numbers first.

The menu does not draw a picture once and keep it. Like the level, it is drawn again in every frame, 60 times per second. That sounds wasteful, but it makes the program simple to follow: the picture always follows from the numbers. Change `pick`, and the next frame shows it. No code has to remember to erase the old arrow.

## Testing

`make test` prints:

```text
menu: every row reached, both ways, for 1 to 10 rows: ok
```

The test checks single steps, both ends, a menu with one row and a menu with none. Then it walks around menus of 1 to 10 rows in both directions and marks every row it sees, one bit per row. At the end all bits must be set, and the pick must be back at 0.

We broke `menu_move` on purpose by leaving out `+ count`. The test stopped with:

```text
Assertion failed: (menu_move(0, 5, -1) == 4), function test_wrap
```

The game itself was run in a hidden window: title, new game, 301 steps, `Escape`, `Escape`, and on through all six levels. The player stood at x = 12.965 when the menu opened and went on from there.

## Common mistakes

- **Leaving out `+ count`.** Going up from row 0 gives -1.
- **Using `IsKeyDown` in a menu.** It is true in every frame while the key is held, 60 times per second. The pick would race. `IsKeyPressed` is true for one frame.
- **Keeping the old pick on a new screen.** Row 4 of 2 rows is nowhere. `open_screen` resets it.
- **Forgetting `SetExitKey`.** The first `Escape` closes the whole game.
- **Handling two screens in one frame.** If `Enter` opens a menu and the code then updates that menu at once, it sees the same `Enter` again and chooses its first row.

## Checkpoint

You are done when

- the arrow wraps around in both directions,
- `Escape` stops the level and `Escape` again goes on,
- "Quit" closes the window without an error,
- `make test` prints the line above.

## Exercises

1. What is `menu_move(0, 3, -1)`? Calculate it by hand.
2. Add a row "Credits" that shows one page of text. Which places in `game.c` change?
3. Let `W` and `S` move the pick, too.
4. What would happen with a step of -7 in a menu of 5 rows? Is that a problem here?

## Answers

1. (0 - 1 + 3) % 3 = 2 % 3 = 2, the last row.
2. The two lists of rows, a new name in the `enum` of screens, `choose_title`, and one function to draw the page. `update_pages` can wait for `Enter`, but it must then go back to the title.
3. Add their `pressed` calls: `pressed(KEY_DOWN) + pressed(KEY_S) - pressed(KEY_UP) - pressed(KEY_W)`. Two keys at once give a step of 2, which the formula handles.
4. (0 - 7 + 5) % 5 = -2 % 5 = -2, a row that does not exist. Our steps are only -1, 0 and 1, and the comment in `menu.h` says so.

## What you learned

- A menu is one number, and the remainder lets it wrap around.
- In C the remainder of a negative number can be negative.
- A level that is not stepped stands still. A pause needs no special code.
- Reset the pick when the screen changes.

## Next

The value column is still empty. The next lesson fills it: [0xCA - Options Screen](chapter-0xCA-options-screen.md).
