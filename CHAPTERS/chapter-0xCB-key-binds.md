# Lesson 0xCB - Key Binds

> **Before you start:** [Lesson 0xCA - Options Screen](chapter-0xCA-options-screen.md)
>
> **Goal:** the player chooses the keys for walking, turning, firing and using. A key that is already taken is swapped, so no action is ever left without a key. By the end you will be able to separate "what the player wants" from "which key that is", and prove with ten thousand random changes that a rule always holds.
>
> **Files:** [`lessons/0xCB-key-binds/`](../lessons/0xCB-key-binds/)

Controls: keys screen: `Enter` on a row waits for a new key, `Escape` keeps the old one. The start keys are the ones from `0xC8`. The mouse and the number keys always work and cannot be changed.

## What you need

- Lesson `0xCA` finished: options, their file, function tables
- Lesson `0x0A`: actions and keys
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| action | something the player can do: walk forward, fire, open a door |
| bind | the connection between an action and a key |
| key code | the number a library uses for a key; raylib uses 87 for W |
| swap | to exchange two things |
| invariant | a rule that is true before and after every change |

## Actions between keys and game

The simulation never asks "is W down?". It gets a command: forward 1, turn 0.02, fire yes. Until now one function in `game.c` turned fixed keys into that command. Now a small table stands between them:

| Action | Start key | Key code |
| --- | --- | --- |
| forward | W | 87 |
| back | S | 83 |
| left | A | 65 |
| right | D | 68 |
| turnleft | Left arrow | 263 |
| turnright | Right arrow | 262 |
| fire | Left Ctrl | 341 |
| use | E | 69 |

The program asks "is the key of `forward` down?". Changing a key means changing one number in the table. The rest of the game does not notice.

This matters for people. A left-handed player wants other keys than a right-handed one, and on a French keyboard the keys of W and A stand in different places.

## The swap rule

What happens when the player gives "use" the key W, which already means "forward"? There are three possible answers:

| Answer | Result |
| --- | --- |
| allow it | W walks and opens doors at once, which is confusing |
| take it away | "forward" has no key, and the player cannot walk |
| swap | "use" gets W, "forward" gets E, the old key of "use" |

Only the swap keeps everything working. Here it is step by step:

```text
before:   forward W   back S   ...   use E
use := W  forward has W already, so forward gets the old key of use
after:    forward E   back S   ...   use W
```

The rule we protect is: every action has a key, and no two actions share one. A rule that is true before and after every change is called an invariant. The start keys fulfill it. A swap only exchanges two keys, so it cannot create a pair. A free key replaces one key, and nobody else has it. So the rule holds forever, however long the player plays with the menu.

## Waiting for a key

The keys screen has two states. Normally the arrow keys move the pick. After `Enter` the row shows "press a key", and the next key that goes down is the answer, whatever it is. In that state `Up` is not a movement. It can become the new key.

One key must stay free: `Escape`. It cancels the wait. If it could be bound, there would be no way out.

## Refuse the whole file

In `0xCA` we repaired a bad settings file number by number. For keys that does not work. Suppose a file says `forward 87` and `back 87`. Which one is wrong? We cannot know. And a file with only two lines leaves six actions open. So a file of keys is taken completely or not at all. When it is refused, the start keys stay.

## The code

```text
src/
  binds.h, binds.c   <- new: the keys, their file, and the command
  game.c             <- changed: keys screen
tests/
  binds_test.c       <- new
```

`axis`, `weapon_key` and the reading of the keys moved from `game.c` into `binds.c`.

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
| `main.c` | calls `game_run` | `0xC0` |
| `game.h` | names `game_run` | `0xC0` |

```c
// src/binds.h
#ifndef BINDS_H
#define BINDS_H

#include "sim.h"

/**
 * @brief Things a key can do
 */
typedef enum {
  ACT_FORWARD, // Walk forward.
  ACT_BACK,    // Walk backward.
  ACT_LEFT,    // Step left.
  ACT_RIGHT,   // Step right.
  ACT_TURN_L,  // Turn left.
  ACT_TURN_R,  // Turn right.
  ACT_FIRE,    // Fire.
  ACT_USE,     // Open doors.
  ACT_COUNT,   // Number of actions.
} action_t;

/**
 * @brief One raylib key per action
 */
typedef struct {
  int key[ACT_COUNT]; // Indexed by action_t.
} binds_t;

/**
 * @brief Set the start keys
 *
 * @param b keys
 * @return none
 */
void binds_reset(binds_t *b);

/**
 * @brief Give an action a new key
 *
 * When another action has the key already, the two actions swap keys, so no
 * action is ever without one.
 *
 * @param b keys
 * @param a action
 * @param key raylib key
 * @return none
 */
void binds_set(binds_t *b, action_t a, int key);

/**
 * @brief Name of an action for the screen and the file
 *
 * @param a action
 * @return name
 */
const char *binds_action(action_t a);

/**
 * @brief Name of a key for the screen
 *
 * @param key raylib key
 * @return name such as "W" or "Left Shift"
 */
const char *binds_key(int key);

/**
 * @brief Write the keys as text
 *
 * @param b keys
 * @param path file
 * @return true on success
 */
bool binds_save(const binds_t *b, const char *path);

/**
 * @brief Read keys, refusing a file that leaves an action without its own key
 *
 * @param b keys, untouched on failure
 * @param path file
 * @return true on success
 */
bool binds_load(binds_t *b, const char *path);

/**
 * @brief Turn the keys and the mouse into one command
 *
 * @param b keys
 * @param sensitivity mouse speed, 1 to 20
 * @param dt seconds since the last frame, for turning with keys
 * @return command, with use and weapon only on the frame the key went down
 */
cmd_t binds_read(const binds_t *b, int sensitivity, float dt);

#endif // BINDS_H
```

```c
// src/binds.c
#include "binds.h"
#include "raymath.h"
#include <stdio.h>
#include <string.h>

// Radians per mouse pixel for each step of sensitivity.
#define MOUSE_STEP 0.0003f
// Turning speed with keys, in radians per second.
#define KEY_TURN 2.7f

// File and screen names, in the order of action_t.
static const char *const ACTIONS[ACT_COUNT] = {
    "forward", "back", "left", "right", "turnleft", "turnright", "fire", "use"};
// Start keys.
static const int START[ACT_COUNT] = {
    KEY_W, KEY_S, KEY_A, KEY_D, KEY_LEFT, KEY_RIGHT, KEY_LEFT_CONTROL, KEY_E};

/**
 * @brief A key without a letter and its name
 */
typedef struct {
  int key;          // raylib key.
  const char *name; // Name.
} key_name_t;

// Names of the keys that print nothing.
static const key_name_t NAMES[] = {{KEY_SPACE, "Space"},
                                   {KEY_ENTER, "Enter"},
                                   {KEY_TAB, "Tab"},
                                   {KEY_LEFT, "Left"},
                                   {KEY_RIGHT, "Right"},
                                   {KEY_UP, "Up"},
                                   {KEY_DOWN, "Down"},
                                   {KEY_LEFT_SHIFT, "Left Shift"},
                                   {KEY_RIGHT_SHIFT, "Right Shift"},
                                   {KEY_LEFT_CONTROL, "Left Ctrl"},
                                   {KEY_RIGHT_CONTROL, "Right Ctrl"},
                                   {KEY_LEFT_ALT, "Left Alt"},
                                   {KEY_RIGHT_ALT, "Right Alt"}};

void binds_reset(binds_t *b) { memcpy(b->key, START, sizeof(START)); }

void binds_set(binds_t *b, action_t a, int key) {
  for (int i = 0; i < ACT_COUNT; ++i)
    if (b->key[i] == key)
      b->key[i] = b->key[a];
  b->key[a] = key;
}

const char *binds_action(action_t a) { return ACTIONS[a]; }

const char *binds_key(int key) {
  static char letter[2];
  for (size_t i = 0; i < sizeof(NAMES) / sizeof(NAMES[0]); ++i)
    if (NAMES[i].key == key)
      return NAMES[i].name;
  letter[0] = key > KEY_SPACE && key < 127 ? (char)key : '?';
  return letter;
}

bool binds_save(const binds_t *b, const char *path) {
  FILE *f = fopen(path, "w");
  for (int i = 0; f != NULL && i < ACT_COUNT; ++i)
    fprintf(f, "%s %d\n", ACTIONS[i], b->key[i]);
  bool ok = f != NULL && ferror(f) == 0;
  return f != NULL && fclose(f) == 0 && ok;
}

/**
 * @brief Whether every action has a key of its own
 *
 * @param b keys
 * @return false for missing or repeated keys
 */
static bool complete(const binds_t *b) {
  for (int i = 0; i < ACT_COUNT; ++i)
    for (int j = 0; j <= i; ++j)
      if (b->key[i] <= 0 || (j < i && b->key[i] == b->key[j]))
        return false;
  return true;
}

/**
 * @brief Read the lines of a file into the keys
 *
 * @param b keys
 * @param f open file
 * @return none
 */
static void read_lines(binds_t *b, FILE *f) {
  char name[16];
  int key;
  while (fscanf(f, "%15s %6d", name, &key) == 2)
    for (int i = 0; i < ACT_COUNT; ++i)
      if (strcmp(name, ACTIONS[i]) == 0)
        b->key[i] = key;
}

bool binds_load(binds_t *b, const char *path) {
  binds_t fresh = {{0}};
  FILE *f = fopen(path, "r");
  if (f == NULL)
    return false;
  read_lines(&fresh, f), fclose(f);
  return complete(&fresh) && (*b = fresh, true);
}

/**
 * @brief Difference of two keys as a number
 *
 * @param b keys
 * @param plus action that counts as 1
 * @param minus action that counts as -1
 * @return -1, 0 or 1
 */
static float axis(const binds_t *b, action_t plus, action_t minus) {
  return (float)(IsKeyDown(b->key[plus]) - IsKeyDown(b->key[minus]));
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

cmd_t binds_read(const binds_t *b, int sensitivity, float dt) {
  Vector2 m = Vector2Scale(GetMouseDelta(), (float)sensitivity * MOUSE_STEP);
  cmd_t c = {.weapon = weapon_key(), .use = IsKeyPressed(b->key[ACT_USE])};
  c.forward = axis(b, ACT_FORWARD, ACT_BACK);
  c.strafe = axis(b, ACT_RIGHT, ACT_LEFT);
  c.turn = axis(b, ACT_TURN_R, ACT_TURN_L) * KEY_TURN * dt + m.x, c.tilt = -m.y;
  return c.fire = IsKeyDown(b->key[ACT_FIRE]) || IsMouseButtonDown(0), c;
}
```

```c
// src/game.c
#include "game.h"
#include "audio.h"
#include "binds.h"
#include "flow.h"
#include "hud.h"
#include "intro.h"
#include "menu.h"
#include "settings.h"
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
// Files next to the program.
#define SETTINGS_FILE "settings.cfg"
#define KEYS_FILE "keys.cfg"

/**
 * @brief Screens
 */
typedef enum {
  ON_TITLE,   // First menu.
  ON_OPTIONS, // Options.
  ON_KEYS,    // Keys.
  ON_INTRO,   // Story.
  ON_PLAY,    // The game.
  ON_TALLY,   // Results of a level.
  ON_DEAD,    // The player lost.
  ON_END,     // Results of the run.
  ON_COUNT,   // Number of screens.
} screen_t;

// Rows of the title menu.
enum { ROW_NEW, ROW_OPTIONS, ROW_QUIT, TITLE_ROWS };
// Texts of these rows.
static const char *const TITLE_TEXT[TITLE_ROWS] = {"New game", "Options",
                                                   "Quit"};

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
// Options.
static settings_t settings;
// Keys.
static binds_t binds;
// True while the keys screen waits for a key.
static bool waiting;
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
 * @brief Make the options take effect and store them
 *
 * @param none
 * @return none
 */
static void apply_settings(void) {
  audio_volume(settings.value[OPT_VOLUME]);
  if (IsWindowFullscreen() != (settings.value[OPT_FULLSCREEN] == 1))
    ToggleFullscreen();
  settings_save(&settings, SETTINGS_FILE);
}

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
 * @brief Move the pick with the up and down keys
 *
 * @param count rows of the menu
 * @return none
 */
static void move_pick(int count) {
  int step = pressed(KEY_DOWN) - pressed(KEY_UP);
  pick = menu_move(pick, count, step);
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
  else if (pick == ROW_OPTIONS)
    open_screen(ON_OPTIONS);
}

/**
 * @brief Update the title menu, where Escape goes back to a waiting level
 *
 * @param none
 * @return none
 */
static void update_title(void) {
  move_pick(TITLE_ROWS);
  if (pressed(KEY_ENTER))
    choose_title();
  else if (pressed(KEY_ESCAPE) && playing)
    resume();
}

/**
 * @brief Change the picked option with the left and right keys
 *
 * @param none
 * @return none
 */
static void change_option(void) {
  int step = pressed(KEY_RIGHT) - pressed(KEY_LEFT);
  if (step != 0)
    settings_change(&settings, (option_t)pick, step), apply_settings();
}

/**
 * @brief Do what the picked row of the options says
 *
 * @param none
 * @return none
 */
static void use_option(void) {
  if (pick < OPT_COUNT)
    change_option();
  else if (pressed(KEY_ENTER))
    open_screen(ON_KEYS);
}

/**
 * @brief Update the options
 *
 * @param none
 * @return none
 */
static void update_options(void) {
  move_pick(OPT_COUNT + 1);
  if (pressed(KEY_ESCAPE))
    open_screen(ON_TITLE);
  else
    use_option();
}

/**
 * @brief Give the picked action the next key that goes down
 *
 * @param none
 * @return none
 */
static void update_binding(void) {
  int key = GetKeyPressed();
  if (key == 0)
    return;
  if (key != KEY_ESCAPE)
    binds_set(&binds, (action_t)pick, key), binds_save(&binds, KEYS_FILE);
  waiting = false;
}

/**
 * @brief Update the keys screen
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  move_pick(ACT_COUNT);
  if (pressed(KEY_ESCAPE))
    open_screen(ON_OPTIONS);
  else
    waiting = pressed(KEY_ENTER);
}

/**
 * @brief Update the keys screen, or wait for the new key
 *
 * @param none
 * @return none
 */
static void update_binds(void) { waiting ? update_binding() : update_keys(); }

/**
 * @brief Add the input of one frame to what the next step will get
 *
 * @param none
 * @return none
 */
static void collect_input(void) {
  cmd_t c = binds_read(&binds, settings.value[OPT_SENSITIVITY], GetFrameTime());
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

// Function that updates or draws one screen.
typedef void (*screen_fn)(void);

// What updates every screen.
static const screen_fn UPDATE[ON_COUNT] = {
    [ON_TITLE] = update_title, [ON_OPTIONS] = update_options,
    [ON_KEYS] = update_binds,  [ON_INTRO] = update_pages,
    [ON_PLAY] = update_play,   [ON_TALLY] = update_pages,
    [ON_DEAD] = update_pages,  [ON_END] = update_pages};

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
 * @brief Text on the right side of an option
 *
 * @param row option number
 * @return value, the view in degrees
 */
static const char *option_value(int row) {
  return TextFormat("%d", settings.value[row] * (row == OPT_VIEW ? 5 : 1));
}

/**
 * @brief Draw the options
 *
 * @param none
 * @return none
 */
static void draw_options(void) {
  menu_title("Options");
  for (int i = 0; i < OPT_COUNT; ++i)
    menu_row(i, OPTIONS[i].name, option_value(i), i == pick);
  menu_row(OPT_COUNT, "keys", "", pick == OPT_COUNT);
}

/**
 * @brief Text on the right side of an action
 *
 * @param row action number
 * @return name of its key
 */
static const char *key_value(int row) {
  bool wanted = waiting && row == pick;
  return wanted ? "press a key" : binds_key(binds.key[row]);
}

/**
 * @brief Draw the keys
 *
 * @param none
 * @return none
 */
static void draw_keys(void) {
  menu_title("Keys");
  for (int i = 0; i < ACT_COUNT; ++i)
    menu_row(i, binds_action((action_t)i), key_value(i), i == pick);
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
 * @brief Draw the story
 *
 * @param none
 * @return none
 */
static void draw_intro(void) { intro_draw(&intro); }

/**
 * @brief Draw no menu, for the running game
 *
 * @param none
 * @return none
 */
static void draw_nothing(void) {}

// What draws every screen over the level.
static const screen_fn DRAW[ON_COUNT] = {
    [ON_TITLE] = draw_title,  [ON_OPTIONS] = draw_options,
    [ON_KEYS] = draw_keys,    [ON_INTRO] = draw_intro,
    [ON_PLAY] = draw_nothing, [ON_TALLY] = draw_page,
    [ON_DEAD] = draw_page,    [ON_END] = draw_page};

/**
 * @brief Draw the level, also behind the menus
 *
 * @param none
 * @return none
 */
static void draw_game(void) {
  float angle = (float)settings.value[OPT_VIEW] * 5.0f;
  float alpha = screen == ON_PLAY ? ticker_alpha(&ticker) : 1.0f;
  if (playing || screen == ON_DEAD)
    view_draw(&sim, view_camera(&sim, last_eye, alpha, angle));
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
  DRAW[screen]();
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
 * @brief Read the options and keys, or use the start values
 *
 * @param none
 * @return none
 */
static void load_options(void) {
  settings_reset(&settings), settings_load(&settings, SETTINGS_FILE);
  binds_reset(&binds), binds_load(&binds, KEYS_FILE);
  apply_settings();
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
  return load_options(), ok;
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
    UPDATE[screen](), update_cursor(), draw();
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

Open "Options", go up once to "keys", and press `Enter`. Choose "use", press `Enter`, then `W`. Two rows change. This is a real `keys.cfg`, written after "forward" first got S and then F:

```text
forward 70
back 87
left 65
right 68
turnleft 263
turnright 262
fire 341
use 69
```

The first change swapped: "forward" got S, "back" got W. The second one took a free key: "forward" got F, and S is free now. If you get lost, delete the file.

The pictures are drawn by Lua scripts inside Aseprite (see `0xC3`), the maps are carved by a script and open in Tiled, and the sounds are synthesized with sox.

## Line by line

### binds.c

- `MOUSE_STEP` and `KEY_TURN` are the turning speeds from the last lesson.
- `ACTIONS` holds the names for the file and the screen, `START` the first keys. Both follow the order of the `enum` in the header.
- `NAMES` lists keys that print no letter, with a name for the screen.
- `binds_reset` copies the start keys with one `memcpy`.
- `binds_set` is the swap. The loop looks for an action that has the new key already and gives it the old key of `a`. After the loop, `a` gets the new key. Try it with a key that `a` has already: the loop finds `a` itself and gives it its own key. Nothing changes, and no special case is needed.
- `binds_action` returns the name of an action.
- `binds_key` returns the name of a key. First it looks in `NAMES`. For letters and digits the key code is the letter itself: 87 is `'W'`. So we put it into a text of one letter. Other keys, such as F5, are shown as `?`. They still work. `letter` is `static`, so it exists after the function has ended. The next call overwrites it, and we draw the text before that.
- `binds_save` writes one line per action, with the same checks as the settings.
- `complete` is the invariant as code. For every action it looks for a missing key and compares with all actions before it: 28 pairs for 8 actions.
- `read_lines` reads pairs of a name and a number and puts them into the table.
- `binds_load` reads into `fresh`, an empty table. Only when it is complete does it replace the real one. `complete(&fresh) && (*b = fresh, true)` reads: if complete, copy, and answer true.
- `axis` and `weapon_key` were explained in `0xC8`. Now `axis` takes actions and looks up their keys.
- `binds_read` makes the command. With sensitivity 8 a movement of 100 pixels gives 100 x 8 x 0.0003 = 0.24 radians.

### game.c, what is new

- `use_option` handles the row under the pick. For the four options, left and right change the value. The fifth row, "keys", opens the keys screen.
- `update_binding` runs while we wait. `GetKeyPressed` returns the code of a key that went down in this frame, or 0. Any key but `Escape` is bound and saved at once. Then the waiting ends.
- `update_keys` moves the pick, goes back on `Escape`, or starts to wait on `Enter`.
- `update_binds` chooses between these two.
- `key_value` and `draw_keys` draw the rows. The waiting row shows "press a key".

### game.c, what changed

- `collect_input` calls `binds_read`.
- `load_options` also reads the keys.
- `update_options` and `draw_options` have one more row.

The rest is unchanged from `0xCA`.

## Under the hood

The `Enter` that starts the waiting does not become the new key itself. raylib collects key presses for one frame. `Enter` goes down in frame 100, and `waiting` becomes true. In frame 101 the list of pressed keys is new and empty. So `GetKeyPressed` returns 0 until the next key goes down. If the code waited in the same frame, it would find the `Enter` again.

A key code names a place on the keyboard, not the letter printed on it. raylib takes the codes from a US keyboard. On a French keyboard the key at the place of W is printed with Z. The code is still 87, and our menu still shows W. The game works, but the name is wrong there. Finding the printed letter needs help from the operating system.

The keys screen has eight actions, but a player can also hold the mouse button to fire or press `1` to `4` for a weapon. If you bind `1` to "use", that key does both. The swap rule covers the eight actions in the table and nothing outside.

## Testing

`make test` prints:

```text
binds: swap, 10000 random changes, file, refused files: ok
```

Single examples show that the swap works once. For the invariant we want more. The test gives random actions random keys, 10,000 times, with only twelve different keys, so that collisions are frequent. After each change it compares all pairs. The random numbers start from a fixed seed, so every run is the same.

Then come the files: a complete one, a missing one, an empty one, one with two lines, and one with the same key twice. After each refusal the keys must be unchanged.

We replaced the swap by a version that leaves both actions on one key. The test stopped with:

```text
Assertion failed: (b.key[ACT_USE] == KEY_W && b.key[ACT_FORWARD] == KEY_E)
```

## Common mistakes

- **Taking a key away.** The other action is dead, and the player may not notice until a door has to be opened.
- **Letting `Escape` be bound.** Then the menu cannot be left.
- **Reading the file into the real table.** A bad file has already destroyed the keys when you notice. Read into a copy.
- **Asking `IsKeyDown` for "use".** The game would try the door in every frame, 60 times per second.
- **Trusting one example.** A rule for all cases needs many cases.

## Checkpoint

You are done when

- giving "use" the key W makes "forward" E,
- `Escape` cancels the wait,
- the keys survive a restart,
- `make test` prints the line above.

## Exercises

1. Start from the first keys. Give "fire" the key E, then "use" the key W. Which keys have "forward", "fire" and "use"?
2. Add a row "start keys" that brings back the table from the beginning.
3. How many pairs does `complete` compare for 10 actions?
4. Give "back" the name of a key from a file with the number -5. What happens, and which line decides it?

## Answers

1. "Fire" gets E and "use" gets Left Ctrl. Then "use" gets W and "forward" gets Left Ctrl. So forward has Left Ctrl, fire has E, use has W.
2. Draw one more row in `draw_keys`, count `ACT_COUNT + 1` rows in `update_keys`, and call `binds_reset` and `binds_save` when it is chosen.
3. 10 x 9 / 2 = 45.
4. The file is refused. `b->key[i] <= 0` in `complete` finds it.

## What you learned

- Actions separate the game from the keyboard.
- A swap keeps the rule "every action has its own key".
- Some files can be repaired, others are taken whole or refused.
- Random tests with a fixed seed check a rule many times and always in the same way.

## Next

Options and keys survive a restart, the level does not. The next lesson saves the whole game: [0xCC - Save Slots](chapter-0xCC-save-slots.md).
