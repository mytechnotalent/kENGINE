# Lesson 0xC7 - Campaign Flow

> **Before you start:** [Lesson 0xC6 - Level Six](chapter-0xC6-level-six.md)
>
> **Goal:** turn six levels into one game. You start in the Gatehouse with a pistol, carry your weapons and your wounds from level to level, try a level again when you die, and see your totals at the end. A small module, `flow`, keeps track of the run.
>
> **Files:** [`lessons/0xC7-campaign-flow/`](../lessons/0xC7-campaign-flow/)

Controls: `WASD` walk, mouse or `Left` / `Right` turns, left click or `Left Ctrl` fires, `1` to `4` choose a weapon, `E` uses doors and lifts, `Enter` goes on after a level or a death, `R` tries the level again, `F1` `F2` `F3` start a new run on easy, normal or hard, `B` lets the bot play, `Esc` quits.

By the end you will be able to explain what has to be remembered between two levels, how a second try can be fair, and how a whole campaign can be tested in a moment.

## What you need

- Lesson `0xC6` (level six) finished
- Lesson `0x95` for death and restart
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| run | one try at the whole campaign, from level one on |
| carry | to take something along into the next level |
| retry | to play the same level again after a death |
| totals | the counters of all finished levels together |
| page | what the window shows: a level, a tally or the end |
| snapshot | a copy of a state at one moment |

## What goes along, and what stays

When you leave a level, some things belong to you and some to the level:

| Goes along | Stays behind |
| --- | --- |
| health and armor | keys |
| weapons | position and view |
| bullets, shells, rockets | enemies, doors, items |
| the weapon in your hand | the message on the screen |

Keys stay because each level has doors of its own. If the red key came along, the red door of level three would open at once, and its red key room would be for nothing.

Wounds come along on purpose. Whoever leaves the Gatehouse with 42 health starts the Cisterns with 42. This makes the medkit near the exit worth a detour.

## The run is a few numbers and a snapshot

```c
typedef struct {
  int level;      // Current level, 0 to CAMPAIGN_COUNT when finished.
  int skill;      // Difficulty.
  bool carrying;  // False before the first level is finished.
  player_t carry; // Player at the end of the last level.
  tally_t total;  // Counters of all finished levels.
  int ticks;      // Steps of all finished levels.
} flow_t;
```

Three functions work on it:

1. `flow_new` clears it and sets the difficulty.
2. `flow_enter` loads the current level and gives the player his things.
3. `flow_finish` adds the counters, copies the player into `carry` and moves to the next level.

A run is a chain: new, enter, play, finish, enter, play, finish, and so on. After level six `flow_finish` answers `false`, and there is nothing left to enter.

## A fair second try

You enter level two with 9 shells and 42 health. You fire all the shells and die. What do you get when you try again?

Not what you had when you died, because that was nothing. Not a fresh player either, because then dying would be a trick to heal. You get what you had **when the level began**: 9 shells and 42 health.

No code was written for this. `carry` is a snapshot from the end of the last level, and only `flow_finish` changes it. A retry is the same call as the first try: `flow_enter`. The compiler helps to keep it so, because `flow_enter` gets the run as `const`. It cannot change a single number in it.

A death also leaves no trace in the totals. Time and kills of a failed try are not counted, since `flow_finish` was never called.

## Three pages

The window now shows one of three pages:

| Page | You see | `Enter` |
| --- | --- | --- |
| `PAGE_LEVEL` | the game | only after a death: try again |
| `PAGE_TALLY` | results of one level, par time, next name | next level |
| `PAGE_END` | totals of the run | a new run |

`check_end` moves from the first page to one of the others. It must count a level once. A finished level stays finished in every later frame, so the function asks two questions: is it done, **and** do we still show the level? After the first yes the page has changed, and the second question says no.

## The code

```c
// src/flow.h
#ifndef FLOW_H
#define FLOW_H

#include "campaign.h"
#include "sim.h"

/**
 * @brief A run through the campaign
 */
typedef struct {
  int level;      // Current level, 0 to CAMPAIGN_COUNT when finished.
  int skill;      // Difficulty.
  bool carrying;  // False before the first level is finished.
  player_t carry; // Player at the end of the last level.
  tally_t total;  // Counters of all finished levels.
  int ticks;      // Steps of all finished levels.
} flow_t;

/**
 * @brief Start a new run at the first level
 *
 * @param f run
 * @param skill 0 easy, 1 normal, 2 hard
 * @return none
 */
void flow_new(flow_t *f, int skill);

/**
 * @brief Load the current level and hand over the carried player
 *
 * Also used to try a level again: the player gets back what they had when
 * the level began.
 *
 * @param f run
 * @param s simulation to fill
 * @return false when the map cannot be loaded or the run is over
 */
bool flow_enter(const flow_t *f, sim_t *s);

/**
 * @brief Count a finished level and move to the next one
 *
 * @param f run
 * @param s simulation at the exit
 * @return true when there is another level
 */
bool flow_finish(flow_t *f, const sim_t *s);

#endif // FLOW_H
```

```c
// src/flow.c
#include "flow.h"
#include <string.h>

void flow_new(flow_t *f, int skill) {
  memset(f, 0, sizeof(*f));
  f->skill = skill;
}

bool flow_enter(const flow_t *f, sim_t *s) {
  if (f->level < 0 || f->level >= CAMPAIGN_COUNT ||
      !sim_load(s, CAMPAIGN[f->level].file, f->skill))
    return false;
  if (f->carrying)
    sim_carry(s, &f->carry);
  return true;
}

/**
 * @brief Add the counters of one level to the totals
 *
 * @param t totals
 * @param l counters of the level
 * @return none
 */
static void add(tally_t *t, const tally_t *l) {
  t->kills += l->kills, t->enemies += l->enemies;
  t->items += l->items, t->item_total += l->item_total;
  t->secrets += l->secrets, t->secret_total += l->secret_total;
  t->score += l->score;
}

bool flow_finish(flow_t *f, const sim_t *s) {
  add(&f->total, &s->tally);
  f->ticks += s->tick;
  f->carry = s->player, f->carrying = true;
  return ++f->level < CAMPAIGN_COUNT;
}
```

```c
// src/game.c
#include "game.h"
#include "audio.h"
#include "bot.h"
#include "campaign.h"
#include "flow.h"
#include "hud.h"
#include "sim.h"
#include "raymath.h"
#include "sprites.h"
#include "ticker.h"
#include "view.h"
#include "world.h"
#include <math.h>
#include <stddef.h>

// Window size at the start.
#define WIDTH 1280
#define HEIGHT 720
// Most steps in one frame, so a long pause does not freeze the game.
#define MAX_TICKS 5
// Vertical view angle in degrees.
#define VIEW_ANGLE 70.0f
// Turning speed with the arrow keys, in radians per second.
#define KEY_TURN 2.7f
// Volume of the sounds, 0 to 10.
#define VOLUME 7
// Turn per pixel of mouse movement, in radians.
#define MOUSE_TURN 0.0025f

// Texts between the levels.
#define COUNTS "kills %d of %d   items %d of %d   secrets %d of %d"
#define WON_TEXT "The campaign is won. Enter: a new run"
#define DEAD_TEXT "You died. Enter: try this level again"

/**
 * @brief What the window shows
 */
typedef enum {
  PAGE_LEVEL, // The level, alive or dead.
  PAGE_TALLY, // Counters of the level just finished.
  PAGE_END,   // Counters of the whole campaign.
} page_t;

// Level in play.
static sim_t sim;
// Run through the campaign.
static flow_t flow;
// What the window shows.
static page_t page;
// The bot, and whether it plays instead of you.
static bot_t bot;
static bool watching;
// Fixed steps.
static ticker_t ticker;
// Input collected since the last step.
static cmd_t pending;
// Eyes one step earlier.
static Vector3 last_eye;

/**
 * @brief Load the current level of the run and start the clock
 *
 * @param none
 * @return false when the map cannot be read
 */
static bool enter_level(void) {
  bool ok = flow_enter(&flow, &sim);
  ticker_init(&ticker, SIM_DT);
  pending = (cmd_t){0}, last_eye = sim_eye(&sim), bot = (bot_t){0};
  page = PAGE_LEVEL;
  return ok;
}

/**
 * @brief Two keys as one number
 *
 * @param plus key for 1
 * @param minus key for -1
 * @return -1, 0 or 1
 */
static float axis(int plus, int minus) {
  return (float)(IsKeyDown(plus) - IsKeyDown(minus));
}

/**
 * @brief Weapon asked for with the keys 1 to 4
 *
 * @param none
 * @return weapon number from 1, 0 for none
 */
static int read_weapon(void) {
  for (int i = 0; i < WEAPON_COUNT; ++i)
    if (IsKeyPressed(KEY_ONE + i))
      return i + 1;
  return 0;
}

/**
 * @brief Read the trigger, the weapon keys and the use key
 *
 * @param none
 * @return none
 */
static void collect_hands(void) {
  int weapon = read_weapon();
  pending.fire = IsKeyDown(KEY_LEFT_CONTROL) || IsMouseButtonDown(0);
  pending.use = pending.use || IsKeyPressed(KEY_E);
  pending.weapon = weapon != 0 ? weapon : pending.weapon;
}

/**
 * @brief Add the input of one frame to what the next step will get
 *
 * @param none
 * @return none
 */
static void collect_input(void) {
  Vector2 mouse = Vector2Scale(GetMouseDelta(), MOUSE_TURN);
  float keys = axis(KEY_RIGHT, KEY_LEFT) * KEY_TURN * GetFrameTime();
  pending.forward = axis(KEY_W, KEY_S), pending.strafe = axis(KEY_D, KEY_A);
  pending.turn += keys + mouse.x, pending.tilt -= mouse.y;
  collect_hands();
}

/**
 * @brief Run one simulation step
 *
 * The bot thinks along even while you play, so B hands over at once.
 *
 * @param none
 * @return none
 */
static void step(void) {
  cmd_t c = bot_think(&bot, &sim);
  last_eye = sim_eye(&sim);
  sim_tick(&sim, watching ? &c : &pending);
  audio_events(sim.events, sim.player.weapon);
  pending.turn = pending.tilt = 0.0f;
  pending.use = false, pending.weapon = 0;
}

/**
 * @brief Start a new run with F1, F2 or F3
 *
 * @param none
 * @return true when one of the keys went down
 */
static bool read_new_run(void) {
  for (int i = 0; i < 3; ++i)
    if (IsKeyPressed(KEY_F1 + i))
      return flow_new(&flow, i), true;
  return false;
}

/**
 * @brief Enter goes on: next level, another try, or a new run at the end
 *
 * @param none
 * @return true when a level has to be loaded
 */
static bool read_enter(void) {
  bool waits = page != PAGE_LEVEL || sim.status == SIM_DEAD;
  if (!waits || !IsKeyPressed(KEY_ENTER))
    return false;
  if (page == PAGE_END)
    flow_new(&flow, flow.skill);
  return true;
}

/**
 * @brief Read the keys that change the run, and B for the bot
 *
 * @param none
 * @return false when a map cannot be read
 */
static bool read_keys(void) {
  bool again = page == PAGE_LEVEL && IsKeyPressed(KEY_R);
  watching = watching != IsKeyPressed(KEY_B);
  return !(read_new_run() || read_enter() || again) || enter_level();
}

/**
 * @brief Count a finished level once and show its results
 *
 * @param none
 * @return none
 */
static void check_end(void) {
  if (page == PAGE_LEVEL && sim.status == SIM_DONE)
    page = flow_finish(&flow, &sim) ? PAGE_TALLY : PAGE_END;
}

/**
 * @brief Run the steps this frame owes
 *
 * @param none
 * @return false when a map cannot be read
 */
static bool update(void) {
  collect_input();
  for (int n = ticker_update(&ticker, GetFrameTime(), MAX_TICKS); n > 0; --n)
    step();
  check_end();
  return read_keys();
}

/**
 * @brief Draw one line of text in the middle
 *
 * @param y distance from the top in pixels
 * @param text text
 * @param c color
 * @return none
 */
static void draw_center(int y, const char *text, Color c) {
  DrawText(text, (WIDTH - MeasureText(text, 26)) / 2, y, 26, c);
}

/**
 * @brief Draw the counters
 *
 * @param t counters
 * @return none
 */
static void draw_counts(const tally_t *t) {
  const char *text = TextFormat(COUNTS, t->kills, t->enemies, t->items,
                                t->item_total, t->secrets, t->secret_total);
  draw_center(HEIGHT / 2 - 10, text, RAYWHITE);
}

/**
 * @brief Draw a headline, a time and counters
 *
 * @param title headline
 * @param t counters
 * @param ticks steps played
 * @return none
 */
static void draw_tally(const char *title, const tally_t *t, int ticks) {
  float seconds = (float)ticks * SIM_DT;
  draw_center(HEIGHT / 2 - 100, title, GOLD);
  draw_center(HEIGHT / 2 - 50,
              TextFormat("time %.1f s   score %d", seconds, t->score),
              RAYWHITE);
  draw_counts(t);
}

/**
 * @brief Draw the results of the level just finished
 *
 * @param none
 * @return none
 */
static void draw_level_end(void) {
  const stage_t *done = &CAMPAIGN[flow.level - 1], *next = done + 1;
  draw_tally(done->name, &sim.tally, sim.tick);
  draw_center(HEIGHT / 2 + 30, TextFormat("par %d s", done->par), RAYWHITE);
  draw_center(HEIGHT / 2 + 90, TextFormat("Enter: on to %s", next->name), GOLD);
}

/**
 * @brief Draw the page that waits for Enter, if there is one
 *
 * @param none
 * @return none
 */
static void draw_result(void) {
  if (page == PAGE_TALLY)
    draw_level_end();
  if (page == PAGE_END)
    draw_tally(WON_TEXT, &flow.total, flow.ticks);
  if (sim.status == SIM_DEAD)
    draw_center(HEIGHT / 2, DEAD_TEXT, GOLD);
}

/**
 * @brief The boss, once it has noticed the player
 *
 * @param none
 * @return boss, or NULL when it sleeps, is dead or does not exist
 */
static const ent_t *awake_boss(void) {
  for (int i = 0; i < ENT_MAX; ++i)
    if (sim.ents[i].kind == K_BOSS && sim.ents[i].awake && !sim.ents[i].dead)
      return &sim.ents[i];
  return NULL;
}

/**
 * @brief Draw the health of the boss as a bar at the top
 *
 * @param e boss, NULL draws nothing
 * @return none
 */
static void draw_boss(const ent_t *e) {
  if (e == NULL)
    return;
  float part = fmaxf(0.0f, e->hp / KINDS[K_BOSS].hp);
  Rectangle bar = {(float)WIDTH * 0.25f, 64.0f, (float)WIDTH * 0.5f, 14.0f};
  DrawRectangleRec(bar, Fade(BLACK, 0.6f));
  bar.width *= part, DrawRectangleRec(bar, part > 0.5f ? ORANGE : RED);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  float alpha = ticker_alpha(&ticker);
  BeginDrawing();
  ClearBackground(BLACK);
  view_draw(&sim, view_camera(&sim, last_eye, alpha, VIEW_ANGLE));
  draw_boss(awake_boss()), draw_result();
  EndDrawing();
}

/**
 * @brief Load the sounds and pictures
 *
 * @param none
 * @return true when every file was found
 */
static bool load_files(void) {
  bool ok = audio_load();
  audio_volume(VOLUME);
  return world_load() && sprites_load() && hud_load() && ok;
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
  DisableCursor();
  flow_new(&flow, 1);
  return load_files() && enter_level();
}

int game_run(void) {
  bool ok = start();
  while (ok && !WindowShouldClose())
    ok = update(), draw();
  hud_unload(), sprites_unload(), world_unload(), audio_unload();
  CloseWindow();
  return ok ? 0 : 1;
}
```

Unchanged files:

| File | What it does | Lesson |
| --- | --- | --- |
| `src/game.h`, `src/main.c` | start of the program | `0xC0` |
| `src/campaign.c`, `src/campaign.h` | names, files and par times of the levels | `0xC0` |
| `src/defs.c`, `src/defs.h` | all numbers of weapons, enemies and items | `0xC0` |
| `src/level.c`, `src/level.h` | walking, rays and lines on a map | `0xC0` |
| `src/json.c`, `src/json.h`, `src/textfile.c`, `src/textfile.h`, `src/tiledmap.c`, `src/tiledmap.h`, `src/sectors.c`, `src/sectors.h` | load a Tiled map into sectors | `0x62` |
| `src/path.c`, `src/path.h` | steps from one cell to all others | `0x36` |
| `src/rng.c`, `src/rng.h` | random numbers that repeat | `0x0E` |
| `src/health.c`, `src/health.h` | health and armor | `0x8A` |
| `src/ticker.c`, `src/ticker.h` | fixed steps | `0x0B` |
| `src/sim.h` | the state of a level in play | `0xC1` |
| `src/player.c`, `src/player.h` | walking, climbing, falling, being hurt | `0xC1` |
| `src/mover.c`, `src/mover.h` | doors and lifts | `0xC1` |
| `src/lines.c`, `src/lines.h` | what lines on the map do | `0xC1` |
| `src/world.c`, `src/world.h` | draws floors, ceilings and walls | `0xC1` |
| `src/item.c`, `src/item.h` | items and what they give | `0xC2` |
| `src/sprites.c`, `src/sprites.h` | enemies and items as pictures | `0xC2` |
| `src/arms.c`, `src/arms.h` | switching weapons and the trigger | `0xC3` |
| `src/shot.c`, `src/shot.h` | bullets, rockets and explosions | `0xC3` |
| `src/hud.c`, `src/hud.h` | weapon in hand and status bar | `0xC3` |
| `src/view.c`, `src/view.h` | camera, level, things and HUD in one call | `0xC3` |
| `src/enemy.c`, `src/enemy.h` | enemies that see, hear, walk and attack | `0xC4` |
| `src/sim.c` | one step of the whole game, final since this lesson | `0xC4` |
| `src/audio.c`, `src/audio.h` | a sound for every event | `0xC5` |
| `src/bot.c`, `src/bot.h` | a player made of code | `0xC5` |

## Build and run

```sh
cd lessons/0xC7-campaign-flow
make run
```

This is the first time that you can play the whole game. The six par times add up to 60 + 105 + 135 + 175 + 210 + 90 = 775 seconds, a little less than 13 minutes. There is no way to save yet, so closing the window ends the run. Saving comes in `0xCC`.

## Line by line

### `flow.c`

- `flow_new` sets everything to zero with `memset`. Then `level` is 0, `carrying` is false and all totals are empty. Only the difficulty is stored after that.
- `flow_enter` refuses a level outside of 0 to 5 and a map that does not load. `sim_load` makes a fresh player. If a level was finished before, `sim_carry` puts health, weapons and rounds over it.
- `add` sums the seven counters. After 8 of 8 kills and 13 of 13 the total is 21 of 21.
- `flow_finish` adds, takes the snapshot and counts the level up. In level six `++f->level` gives 6, and 6 < 6 is false.

### `game.c`: the run

- `enter_level` calls `flow_enter`, starts the clock, clears the bot and shows the level.
- `read_new_run` starts over with `F1` to `F3`.
- `read_enter` decides what `Enter` means. While you play it means nothing. At the end it starts a new run with the same difficulty.
- `read_keys` joins these with `R` and `B`. If any of them asks for a level, it is loaded.
- `check_end` is the change of pages from above. `update` calls it after the steps of a frame.

### `game.c`: the pages

- `draw_tally` draws a title, time, score and, with `draw_counts`, the counters. It serves both the level and the run, because both have a `tally_t`.
- `draw_level_end` uses `flow.level - 1`. The run has already moved on, so the finished level is one back.
- `draw_result` picks the page or the text after a death.
- `awake_boss` and `draw_boss` are from `0xC6`.
- `axis`, `read_weapon`, `collect_hands`, `collect_input`, `step`, `draw_center`, `draw`, `load_files`, `start` and `game_run` work as before. `start` also begins the first run on normal.

## Under the hood

- **`flow` knows no window.** It has no page and no key. That is why the tests can play the campaign, and why the shell in `0xCE` can use it without a change.
- **A copy is the simplest memory.** `player_t` holds no pointers, so `f->carry = s->player` is a complete snapshot.
- **`carry` holds more than it gives.** The keys are in the copy, but `sim_carry` leaves them out. The rule stands in one place.
- **Gear changes the balance.** With carried weapons the bot has 200 bullets at the end of level four. Lesson `0xD2` looks at that with numbers.

## Testing

`make test` runs `tests/campaign_flow_test.c`:

- a new run starts in level one with a pistol and empty totals
- health, armor, weapons and rounds go along
- keys stay behind, and the new level has its own start, clock and score
- a retry gives back the shells and the health from the beginning of the level
- a death adds nothing to the totals
- counters and times of three levels add up
- after level six there is no next level, and none can be entered
- the bot plays the whole campaign on every difficulty without dying

```
skill 0: 387.2 s, kills 77 of 77, items 74 of 105, score 26000
skill 1: 397.1 s, kills 77 of 77, items 81 of 105, score 26175
skill 2: 403.0 s, kills 77 of 77, items 84 of 105, score 26250
campaign flow: all tests passed
```

77 enemies and 105 items are in the game. The bot leaves items behind that would not help it.

We also ran the program itself in a hidden window with the bot at the keys. It passed five tally pages and reached the end page.

Two broken versions were tried. If `flow_enter` forgets the carried player, `test_carry` fails. If `sim_carry` also copies the keys, `test_left_behind` fails.

## Common mistakes

- **Taking the snapshot at death.** The player then starts again with nothing, forever.
- **Counting a level in every frame.** The totals explode. Count on the change of the page.
- **Carrying the whole player.** Position and keys of the old level appear in the new one.
- **Healing on retry.** Dying becomes the best medkit of the game.

## Checkpoint

- After the Gatehouse you see your results, and `Enter` brings you to the Cisterns with your shotgun.
- After a death you have the same health and rounds as when the level began.
- `make test` prints three finished campaigns.

## Exercises

1. You finish level three with 20 health. What do you have after two deaths in level four?
2. What is `flow.level` while the tally page of level two is shown?
3. Give the player at least 50 health at the start of each level. Where does it belong?
4. Count the deaths of a run and show them at the end. What has to change?

## Answers

1. 20 health, each time. Only a finished level changes the snapshot.
2. 2. Level two is number 1, counted from 0, and `flow_finish` has already added one.
3. In `flow_finish`, on the snapshot: if `f->carry.health.hp` is below 50, set it to 50. Then every retry gets it too.
4. A counter in `flow_t`. `flow_enter` cannot raise it, because the run is `const` there. Add a function `flow_died` and call it once when the status becomes `SIM_DEAD`.

## What you learned

- Between levels a game has to remember little: a number, a player and some totals.
- A snapshot from the end of the last level makes the retry fair, without extra code.
- `const` can guard a rule of the game.
- Things that happen once must be counted on a change, not on a state.

## Next

[Lesson 0xC8 - Intro Screen](chapter-0xC8-intro-screen.md): the story that is told before the first level begins.
