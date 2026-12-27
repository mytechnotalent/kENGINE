# Lesson 0xE4 - Profiling

> **Before you start:** [Lesson 0xE3 - Frame Budget](chapter-0xE3-frame-budget.md)
>
> **Goal:** "drawing is slow" is not precise enough to act on. A profiler tells us which function needs how much time. We build a small one with named zones, put them into the simulation and the drawing, and let it find the place where work is worth it. By the end you will be able to read a profile, tell own time from total time, and know what the measuring itself costs.
>
> **Files:** [`lessons/0xE4-profiling/`](../lessons/0xE4-profiling/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses. `F3` shows and hides the measurements.

## What you need

- Lesson `0xE3` (frame budget) finished
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| profiler | a tool that shows where a program spends its time |
| zone | a named piece of code that is measured |
| nested | one inside the other |
| total time | the time from the beginning of a zone to its end |
| own time | the total time without the zones inside |
| hot spot | the place that needs the most time |
| nanosecond, ns | a millionth of a millisecond |
| stack | a pile: what was put on last is taken off first |

## Guess first

Before you read on, write down your guess. Which of these needs the most processor time in our game: the enemies with their path finding, the shots, the sprites, or the walls?

I ask because people who write games guess wrong all the time, including me. A profile is a list that ends the discussion.

## Zones

A zone has a name, a beginning and an end:

```c
prof_begin("walls");
world_draw(...);
prof_end();
```

The profiler reads the clock at both ends and adds the difference to the zone "walls". It also counts the visits.

Zones can be nested. A frame may take 11 ms like this:

```text
frame   |--2--|-----walls 5-----|---sprites 3---|-1-|
```

The **total** time of "frame" is 11 ms. But 5 of them belong to the walls and 3 to the sprites. Its **own** time is 11 - 5 - 3 = 3 ms. If we listed only total times, "frame" would always be at the top and would tell us nothing. Own times can be added up: 3 + 5 + 3 = 11.

## What I measured

The bot plays The Archive, the level with the longest frames. The machine is a Mac Studio with an Apple M2 Max, 12 processor cores and 32 GB of memory, macOS 27.3.1, raylib 6.2, on December 26, 2026.

```text
The Archive, 5412 frames, milliseconds per frame
zone        calls      total        own   share
step         5412     0.0030     0.0003    0.1%
doors        5412     0.0005     0.0005    0.2%
player       5412     0.0002     0.0002    0.1%
items        5412     0.0004     0.0004    0.1%
weapons      5412     0.0001     0.0001    0.0%
enemies      5412     0.0014     0.0014    0.5%
shots        5412     0.0002     0.0002    0.1%
walls        5412     0.2086     0.2086   72.5%
sprites      5412     0.0763     0.0763   26.5%
one step: 0.0020 ms without, 0.0023 ms with the profiler
one visit: 2.1 ns off, 53.8 ns on
```

How to read it:

- **walls: 72.5%.** Almost three quarters of the processor time goes into describing walls, floors and ceilings. They do not move, and yet we send every corner again in every frame. This is the hot spot.
- **sprites: 26.5%.**
- **step: 1%.** All of the simulation together. The enemies need half of that.

Three other runs on the same day put the walls between 72% and 77%. The order was always the same.

Now the most important conclusion, and it is about what we do **not** do. Suppose we made the enemies ten times faster. That is difficult work, with new mistakes in it. The gain: 0.0013 ms of 0.29 ms, less than half a percent. Nobody would ever see it. If we make the walls three times faster, half of all the time is gone.

The rule behind it is called Amdahl's law: you can never gain more than the share a part has.

## Measuring is not free

The last two lines show the price. A visit of a zone costs 54 ns, because the clock is read twice. A step enters seven zones, so the profiler adds about 0.0003 ms to a step of 0.0020. That is 15% more. For the walls, 54 ns of 208,600 are nothing.

So a profiler distorts small things and large things differently. Never put a zone around something that takes only a few nanoseconds.

Switched off, a visit costs 2 ns: one question, "am I on?", and back. That is why the zones may stay in the finished game. They are switched on together with the panel.

## The code

```text
src/
  prof.h, prof.c      <- new: the profiler
  sim.c               <- changed: seven zones around the step
  game.c              <- changed: three zones around the drawing
  meter.c             <- changed: shows the zones, switches them on
tools/
  profile.c           <- new: the measurement
  replay.c            <- changed: zones around walls and sprites
tests/
  prof_test.c         <- new
Makefile              <- changed: one more tool for make measure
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
| `savegame.h`, `savegame.c` | the whole game as a file | `0xCC`, version in `0xDE` |
| `ending.h`, `ending.c` | results of a level and of the run | `0xCD` |
| `main.c` | calls `game_run` | `0xC0` |
| `game.h` | names `game_run` | `0xC0` |
| `polish.h`, `polish.c` | shaking, flashes, sparks and footsteps | `0xDA` |
| `polish_draw.h`, `polish_draw.c` | draws and plays them | `0xDA` |
| `notes.h`, `notes.c` | turns the changes into release notes | `0xDD` |
| `version.h` | the one version number | `0xDE` |
| `credits.h`, `credits.c` | names after the ending | `0xDF` |
| `shell.h`, `shell.c` | the screens and menus as one list | `0xCE`, credits in `0xDF` |
| `stopwatch.h`, `stopwatch.c` | milliseconds on a steady clock | `0xE0` |
| `frametime.h`, `frametime.c` | average, slow and worst time | `0xE0` |
| `panel.h`, `panel.c` | lines of text over the picture | `0xE0` |
| `meter.h`, `meter.c` | measures the running game, `F3` | `0xE0`, grows until `0xE6` |
| `memuse.h`, `memuse.c` | most memory in use | `0xE1` |
| `laps.h`, `laps.c` | times of one job after the other | `0xE2` |
| `budget.h`, `budget.c` | the parts of a frame | `0xE3` |

```c
// src/prof.h
#ifndef PROF_H
#define PROF_H

#include <stdbool.h>

// Most zones with different names.
#define ZONE_MAX 32

/**
 * @brief Times of one zone
 */
typedef struct {
  const char *name; // Name.
  int calls;        // How often the zone was entered.
  double total;     // Milliseconds between begin and end.
  double inner;     // The part of total spent in zones inside this one.
} zone_t;

/**
 * @brief Switch the measuring on or off, and forget all zones
 *
 * While it is off, the other functions return at once.
 *
 * @param on true to measure
 * @return none
 */
void prof_enable(bool on);

/**
 * @brief Use another clock, so that a test can say what time it is
 *
 * @param clock function that returns milliseconds, NULL for the real clock
 * @return none
 */
void prof_clock(double (*clock)(void));

/**
 * @brief Enter a zone, inside the zone that is open now
 *
 * @param name name, must stay valid
 * @return none
 */
void prof_begin(const char *name);

/**
 * @brief Leave the zone that was entered last
 *
 * @param none
 * @return none
 */
void prof_end(void);

/**
 * @brief Leave a zone and enter the next one
 *
 * @param name name of the next zone
 * @return none
 */
void prof_next(const char *name);

/**
 * @brief Number of zones
 *
 * @param none
 * @return count
 */
int prof_count(void);

/**
 * @brief One zone, in the order of the first visit
 *
 * @param i number from 0 to prof_count() - 1
 * @return copy of the zone
 */
zone_t prof_zone(int i);

/**
 * @brief Time spent in a zone itself, not in the zones inside it
 *
 * @param z zone
 * @return milliseconds
 */
double prof_own(const zone_t *z);

#endif // PROF_H
```

```c
// src/prof.c
#include "prof.h"
#include "stopwatch.h"
#include <stddef.h>
#include <string.h>

// Most zones open at the same time.
#define DEPTH_MAX 16

/**
 * @brief A zone that was entered and not yet left
 */
typedef struct {
  zone_t *zone; // Zone, NULL when no place was left for it.
  double start; // Clock when it was entered.
} open_t;

// All zones.
static zone_t zones[ZONE_MAX];
// Zones stored.
static int count;
// Open zones, the innermost one last.
static open_t stack[DEPTH_MAX];
// Number of open zones, may be larger than DEPTH_MAX.
static int depth;
// Whether anything is measured.
static bool enabled;
// Clock.
static double (*now)(void) = watch_ms;

void prof_enable(bool on) { enabled = on, count = 0, depth = 0; }

void prof_clock(double (*clock)(void)) {
  now = clock == NULL ? watch_ms : clock;
}

/**
 * @brief Find a zone by its name, or make a new one
 *
 * @param name name
 * @return zone, NULL when all places are taken
 */
static zone_t *find(const char *name) {
  for (int i = 0; i < count; ++i)
    if (zones[i].name == name || strcmp(zones[i].name, name) == 0)
      return &zones[i];
  if (count == ZONE_MAX)
    return NULL;
  return zones[count] = (zone_t){.name = name}, &zones[count++];
}

void prof_begin(const char *name) {
  if (!enabled)
    return;
  if (depth < DEPTH_MAX)
    stack[depth] = (open_t){find(name), now()};
  ++depth;
}

/**
 * @brief Add a visit to its zone and to the zone around it
 *
 * @param at place in the stack
 * @param ms length of the visit
 * @return none
 */
static void add(int at, double ms) {
  zone_t *z = stack[at].zone;
  if (z != NULL)
    ++z->calls, z->total += ms;
  if (at > 0 && stack[at - 1].zone != NULL)
    stack[at - 1].zone->inner += ms;
}

void prof_end(void) {
  if (!enabled || depth == 0)
    return;
  if (--depth < DEPTH_MAX)
    add(depth, now() - stack[depth].start);
}

void prof_next(const char *name) { prof_end(), prof_begin(name); }

int prof_count(void) { return count; }

zone_t prof_zone(int i) { return zones[i]; }

double prof_own(const zone_t *z) { return z->total - z->inner; }
```

```c
// src/sim.c
#include "sim.h"
#include "arms.h"
#include "enemy.h"
#include "item.h"
#include "lines.h"
#include "mover.h"
#include "player.h"
#include "prof.h"
#include "shot.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Seconds a message stays on the HUD.
#define MESSAGE_TIME 3.0f
// Seed of every level, so that the same input gives the same game.
#define SEED 1993u
// Room above the head at which a rising lift turns round, in units. A lift
// rises 0.033 units per step.
#define HEAD_ROOM 0.05f

/**
 * @brief Count one placed thing in the totals
 *
 * @param s simulation
 * @param k kind
 * @return none
 */
static void count_thing(sim_t *s, kind_t k) {
  if (kind_is_enemy(k))
    ++s->tally.enemies;
  if (kind_is_item(k))
    ++s->tally.item_total;
}

/**
 * @brief Place one thing from the map
 *
 * @param s simulation
 * @param i thing index
 * @return none
 */
static void place(sim_t *s, int i) {
  const thing_t *t = &s->level.map.things[i];
  Vector2 pos = {(float)t->x + 0.5f, (float)t->y + 0.5f};
  kind_t k = kind_find(t->type);
  s->ents[i] = (ent_t){.kind = k, .pos = pos, .hp = KINDS[k].hp};
  s->ents[i].z = level_floor(&s->level, pos, 0.1f);
  count_thing(s, k);
}

/**
 * @brief Count the secret lines
 *
 * @param s simulation
 * @return none
 */
static void count_secrets(sim_t *s) {
  for (int i = 0; i < s->level.map.line_count; ++i)
    if (s->level.map.lines[i].special == SP_SECRET)
      ++s->tally.secret_total;
}

/**
 * @brief Place every thing and count the secrets
 *
 * @param s simulation
 * @return none
 */
static void populate(sim_t *s) {
  count_secrets(s);
  for (int i = 0; i < s->level.map.thing_count; ++i)
    place(s, i);
}

bool sim_load(sim_t *s, const char *path, int skill) {
  memset(s, 0, sizeof(*s));
  if (!level_load(&s->level, path))
    return false;
  s->skill = skill < 0 ? 0 : (skill > 2 ? 2 : skill);
  rng_seed(&s->rng, SEED), player_spawn(s), populate(s);
  return enemy_navigate(s), true;
}

void sim_carry(sim_t *s, const player_t *from) {
  s->player.health = from->health;
  s->player.weapon = from->weapon;
  memcpy(s->player.ammo, from->ammo, sizeof(from->ammo));
  memcpy(s->player.owned, from->owned, sizeof(from->owned));
}

/**
 * @brief Mark the sectors touched by the player or a living enemy
 *
 * @param s simulation
 * @param busy flags per sector id
 * @return none
 */
static void mark_bodies(const sim_t *s, bool busy[DEF_MAX]) {
  level_mark(&s->level, s->player.pos, PLAYER_RADIUS, busy);
  for (int i = 0; i < ENT_MAX; ++i)
    if (kind_is_enemy(s->ents[i].kind) && !s->ents[i].dead)
      level_mark(&s->level, s->ents[i].pos, PLAYER_RADIUS, busy);
}

/**
 * @brief Send every returning lift under the player down again
 *
 * @param s simulation
 * @return none
 */
static void turn_lifts(sim_t *s) {
  bool under[DEF_MAX] = {false};
  level_mark(&s->level, s->player.pos, PLAYER_RADIUS, under);
  for (int i = 1; i < DEF_MAX; ++i)
    if (under[i] && s->level.movers[i].lift &&
        s->level.movers[i].state == MOVE_BACK)
      s->level.movers[i].state = MOVE_AWAY;
}

/**
 * @brief Whether a rising lift is about to press the player against a ceiling
 *
 * A player who stands half on a lift keeps the ceiling next to it above one
 * shoulder.
 *
 * @param s simulation
 * @return true when less than HEAD_ROOM is left
 */
static bool pinched(const sim_t *s) {
  const player_t *p = &s->player;
  return !level_fits(&s->level, p->pos, p->z, PLAYER_RADIUS,
                     PLAYER_HEIGHT + HEAD_ROOM);
}

/**
 * @brief Move the doors, lifts and the message clock
 *
 * @param s simulation
 * @return none
 */
static void tick_world(sim_t *s) {
  bool busy[DEF_MAX] = {false};
  mark_bodies(s, busy);
  pinched(s) ? turn_lifts(s) : (void)0;
  mover_tick(&s->level, busy, SIM_DT);
  s->message_time = fmaxf(0.0f, s->message_time - SIM_DT);
  ++s->tick;
}

/**
 * @brief Let everything act once, one zone of the profiler after the other
 *
 * @param s simulation
 * @param c player intent
 * @return none
 */
static void act(sim_t *s, const cmd_t *c) {
  Vector2 before = s->player.pos;
  prof_begin("doors"), tick_world(s);
  prof_next("player"), player_tick(s, c), lines_walk(s, before);
  prof_next("items"), item_tick(s), prof_next("weapons"), arms_tick(s, c);
  prof_next("enemies"), enemy_tick(s), prof_next("shots"), shot_tick(s);
  prof_end();
}

void sim_tick(sim_t *s, const cmd_t *c) {
  s->events = 0;
  if (s->status == SIM_PLAYING)
    prof_begin("step"), act(s, c), prof_end();
}

void sim_say(sim_t *s, const char *text) {
  snprintf(s->message, sizeof(s->message), "%s", text);
  s->message_time = MESSAGE_TIME;
}

Vector3 sim_eye(const sim_t *s) {
  return (Vector3){s->player.pos.x, s->player.z + PLAYER_EYE, s->player.pos.y};
}

Vector3 sim_look(const sim_t *s) {
  float c = cosf(s->player.pitch);
  return (Vector3){sinf(s->player.yaw) * c, sinf(s->player.pitch),
                   -cosf(s->player.yaw) * c};
}
```

```c
// src/game.c
#include "game.h"
#include "audio.h"
#include "binds.h"
#include "credits.h"
#include "ending.h"
#include "flow.h"
#include "hud.h"
#include "intro.h"
#include "menu.h"
#include "meter.h"
#include "polish_draw.h"
#include "prof.h"
#include "savegame.h"
#include "settings.h"
#include "shell.h"
#include "sprites.h"
#include "ticker.h"
#include "version.h"
#include "view.h"
#include "world.h"
#include "rlgl.h"

// Window size at the start.
#define WIDTH 1280
#define HEIGHT 720
// Most steps in one frame, so a long pause does not freeze the game.
#define MAX_TICKS 5
// Files next to the program.
#define SETTINGS_FILE "settings.cfg"
#define KEYS_FILE "keys.cfg"

// Level in play.
static sim_t sim;
// Run through the campaign.
static flow_t flow;
// Menus.
static shell_t shell;
// Options.
static settings_t settings;
// Keys.
static binds_t binds;
// Story.
static intro_t intro;
// Names after the ending.
static credits_t credits;
// Fixed steps.
static ticker_t ticker;
// Shaking, flashes, sparks and footsteps.
static polish_t polish;
// Input collected since the last step.
static cmd_t pending;
// Eyes one step earlier.
static Vector3 last_eye;
// True while the keys screen waits for a key.
static bool waiting;
// False after the player chose to quit.
static bool running;
// Line below the menus.
static const char *note = "";

/**
 * @brief Make the options take effect and store them
 *
 * @param none
 * @return none
 */
static void apply_settings(void) {
  audio_volume(settings.value[OPT_VOLUME]);
  polish_volume(settings.value[OPT_VOLUME]);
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
  ticker_init(&ticker, SIM_DT), polish_reset(&polish, &sim);
  pending = (cmd_t){0}, last_eye = sim_eye(&sim), note = "";
  shell_go(&shell, SCR_PLAY);
}

/**
 * @brief Load the current level of the run and play it
 *
 * @param none
 * @return none
 */
static void enter_level(void) {
  meter_load();
  running = flow_enter(&flow, &sim);
  meter_loaded("level");
  resume();
}

/**
 * @brief Load or save the slot of a row
 *
 * @param command CMD_LOAD or CMD_SAVE
 * @param row slot number
 * @return none
 */
static void use_slot(command_t command, int row) {
  if (command == CMD_SAVE)
    note = save_write(save_path(row), &flow, &sim) ? "Saved" : "Not saved!";
  else if (save_read(save_path(row), &flow, &sim))
    resume();
  else
    note = "This slot is empty or damaged";
}

/**
 * @brief Do what a menu row asks for when it concerns the level in play
 *
 * @param command command
 * @param row row it belongs to
 * @return none
 */
static void execute_level(command_t command, int row) {
  if (command == CMD_RETRY)
    enter_level();
  if (command == CMD_LOAD || command == CMD_SAVE)
    use_slot(command, row);
}

/**
 * @brief Do what a menu row asks for when it concerns the program
 *
 * @param command command
 * @param row row it belongs to
 * @param step direction of a change
 * @return none
 */
static void execute(command_t command, int row, int step) {
  if (command == CMD_NEW)
    flow_new(&flow, row), intro = (intro_t){0};
  if (command == CMD_CHANGE && row < OPT_COUNT)
    settings_change(&settings, (option_t)row, step), apply_settings();
  waiting = command == CMD_BIND, running = running && command != CMD_QUIT;
}

/**
 * @brief Read the menu keys
 *
 * @param none
 * @return keys pressed on this frame
 */
static press_t read_press(void) {
  return (press_t){IsKeyPressed(KEY_DOWN) - IsKeyPressed(KEY_UP),
                   IsKeyPressed(KEY_RIGHT) - IsKeyPressed(KEY_LEFT),
                   IsKeyPressed(KEY_ENTER), IsKeyPressed(KEY_ESCAPE)};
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
    binds_set(&binds, (action_t)shell.pick, key), binds_save(&binds, KEYS_FILE);
  waiting = false;
}

/**
 * @brief Update a menu screen
 *
 * @param none
 * @return none
 */
static void update_menu(void) {
  int row;
  press_t p = read_press();
  command_t command = shell_input(&shell, p, &row);
  if (p.move != 0 || p.step != 0 || p.enter || p.back)
    audio_click(), note = "";
  execute(command, row, p.step), execute_level(command, row);
}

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
  rng_t chance = sim.rng;
  last_eye = sim_eye(&sim);
  sim_tick(&sim, &pending), polish_step(&polish, &sim, chance);
  audio_events(sim.events, sim.player.weapon), polish_sound(&polish);
  pending.turn = pending.tilt = 0.0f;
  pending.use = false, pending.weapon = 0;
}

/**
 * @brief Leave the level when it is won or lost
 *
 * @param none
 * @return none
 */
static void check_end(void) {
  if (sim.status == SIM_DEAD)
    shell_go(&shell, SCR_DEAD);
  if (sim.status == SIM_DONE)
    shell_go(&shell, flow_finish(&flow, &sim) ? SCR_TALLY : SCR_ENDING);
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
    shell_go(&shell, SCR_PAUSE);
  check_end();
}

/**
 * @brief Move the story or the credits
 *
 * @param press true on the frame Enter went down
 * @return true when the page is over
 */
static bool turn_page(bool press) {
  if (shell.screen == SCR_INTRO)
    return intro_tick(&intro, press, GetFrameTime());
  if (shell.screen != SCR_CREDITS)
    return press;
  return credits_tick(&credits, IsKeyDown(KEY_DOWN), GetFrameTime()) || press ||
         IsKeyPressed(KEY_ESCAPE);
}

/**
 * @brief Update the screens that wait for Enter
 *
 * @param none
 * @return none
 */
static void update_pages(void) {
  if (!turn_page(IsKeyPressed(KEY_ENTER)))
    return;
  screen_t to = shell_next(shell.screen);
  credits = (credits_t){0};
  to == SCR_PLAY ? enter_level() : shell_go(&shell, to);
}

/**
 * @brief Update the current screen
 *
 * @param none
 * @return none
 */
static void update_screen(void) {
  if (shell.screen < SCR_INTRO)
    waiting ? update_binding() : update_menu();
  else
    shell.screen == SCR_PLAY ? update_play() : update_pages();
}

/**
 * @brief Text on the right side of a menu row
 *
 * @param row row number
 * @return value, empty for rows without one
 */
static const char *row_value(int row) {
  if (shell.screen == SCR_OPTIONS && row < OPT_COUNT)
    return TextFormat("%d", settings.value[row] * (row == OPT_VIEW ? 5 : 1));
  if (shell.screen == SCR_KEYS)
    return waiting && row == shell.pick ? "press a key"
                                        : binds_key(binds.key[row]);
  return "";
}

/**
 * @brief Draw a menu
 *
 * @param none
 * @return none
 */
static void draw_menu(void) {
  int count;
  const row_t *rows = shell_rows(shell.screen, &count);
  menu_title(shell_title(shell.screen));
  for (int i = 0; i < count; ++i)
    menu_row(i, rows[i].text, row_value(i), i == shell.pick);
  menu_note(0.92f, note);
}

/**
 * @brief Draw the results of a level
 *
 * @param none
 * @return none
 */
static void draw_tally(void) {
  ending_draw(CAMPAIGN[flow.level - 1].name, &sim.tally, sim.tick);
  menu_note(0.8f, TextFormat("Next: %s", CAMPAIGN[flow.level].name));
}

/**
 * @brief Draw the results of the whole run
 *
 * @param none
 * @return none
 */
static void draw_ending(void) {
  ending_draw("The keep is dark again", &flow.total, flow.ticks);
  menu_note(0.8f, TextFormat("Rank: %s", ending_rank(&flow.total)));
}

/**
 * @brief Draw the level, the sparks, the HUD and the flashes
 *
 * @param c camera that already shakes
 * @return none
 */
static void draw_level(Camera3D c) {
  BeginMode3D(c), prof_begin("walls"), world_draw(&sim.level, c.position);
  prof_next("sprites"), sprites_draw(&sim, c.position);
  polish_sparks(&polish), EndMode3D();
  prof_next("hud"), hud_draw(&sim), polish_flash(&polish);
  prof_end();
}

/**
 * @brief Draw the level behind the menus while a run is going on
 *
 * @param none
 * @return none
 */
static void draw_game(void) {
  float angle = (float)settings.value[OPT_VIEW] * 5.0f;
  float alpha = shell.screen == SCR_PLAY ? ticker_alpha(&ticker) : 1.0f;
  Camera3D c = view_camera(&sim, last_eye, alpha, angle);
  if (sim.tick > 0 && (shell.playing || shell.screen == SCR_DEAD))
    draw_level(polish_camera(&polish, c));
}

/**
 * @brief Draw a page without a menu
 *
 * @param none
 * @return none
 */
static void draw_page(void) {
  if (shell.screen == SCR_INTRO)
    intro_draw(&intro);
  if (shell.screen == SCR_TALLY)
    draw_tally();
  if (shell.screen >= SCR_ENDING)
    shell.screen == SCR_ENDING ? draw_ending() : credits_draw(&credits);
}

/**
 * @brief Draw the menu, story, results or credits of the current screen
 *
 * @param none
 * @return none
 */
static void draw_screen(void) {
  if (shell.screen < SCR_INTRO)
    draw_menu();
  else
    draw_page();
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing(), ClearBackground(BLACK);
  draw_game(), draw_screen(), meter_draw();
  rlDrawRenderBatchActive(), meter_part(PART_DRAW);
  EndDrawing(), meter_part(PART_WAIT);
}

/**
 * @brief Hide the mouse while playing and show it in menus
 *
 * @param none
 * @return none
 */
static void update_cursor(void) {
  bool play = shell.screen == SCR_PLAY;
  if (play && !IsCursorHidden())
    DisableCursor();
  if (!play && IsCursorHidden())
    EnableCursor();
}

/**
 * @brief Everything that happens before the picture is drawn
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_screen(), update_cursor();
  meter_part(PART_UPDATE);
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
 * @brief Open the window
 *
 * @param none
 * @return none
 */
static void open_window(void) {
  SetConfigFlags(FLAG_VSYNC_HINT);
  InitWindow(WIDTH, HEIGHT, VERSION_TITLE), SetExitKey(KEY_NULL);
  meter_loaded("window");
}

/**
 * @brief Open the window and load everything
 *
 * @param none
 * @return true when every file was found
 */
static bool start(void) {
  meter_load(), open_window();
  bool ok = audio_load();
  ok = polish_load() && ok, meter_loaded("sounds");
  ok = world_load() && ok, ok = sprites_load() && ok, ok = hud_load() && ok;
  meter_loaded("pictures"), load_options();
  return meter_loaded("options"), ok;
}

/**
 * @brief Free everything and close the window
 *
 * @param none
 * @return none
 */
static void stop(void) {
  hud_unload(), sprites_unload(), world_unload();
  polish_unload(), audio_unload();
  CloseWindow();
}

/**
 * @brief Remember the length of the last frame and look at the F3 key
 *
 * @param none
 * @return none
 */
static void measure(void) {
  meter_frame(GetFrameTime() * 1000.0f);
  if (IsKeyPressed(KEY_F3) && !waiting)
    meter_toggle();
}

int game_run(void) {
  bool ok = running = start();
  shell_go(&shell, SCR_TITLE);
  while (running && !WindowShouldClose())
    measure(), update(), draw();
  stop();
  return ok ? 0 : 1;
}
```

```c
// src/meter.c
#include "meter.h"
#include "frametime.h"
#include "laps.h"
#include "memuse.h"
#include "panel.h"
#include "prof.h"
#include "raylib.h"
#include "stopwatch.h"

// Rate the budget is made for, in frames per second.
#define RATE 60

// Frame times of the last seconds.
static frametime_t frames;
// Parts of the current frame.
static budget_t budget;
// Work of the last frames.
static frametime_t work;
// Parts of the last loading.
static laps_t loading;
// True while the panel is shown.
static bool shown;

void meter_frame(float ms) {
  frametime_add(&frames, ms), frametime_add(&work, budget_work(&budget));
  budget_start(&budget, watch_ms());
}

void meter_part(part_t p) { budget_end(&budget, p, watch_ms()); }

void meter_load(void) { laps_start(&loading, watch_ms()); }

void meter_loaded(const char *name) {
  float ms = laps_mark(&loading, name, watch_ms());
  TraceLog(LOG_INFO, "LOAD: %s %.1f ms", name, ms);
}

void meter_toggle(void) { shown = !shown, prof_enable(shown); }

/**
 * @brief Write the frame times
 *
 * @param none
 * @return none
 */
static void draw_pace(void) {
  pace_t p = frametime_pace(&frames);
  panel_line(TextFormat("frame %.1f ms, %.0f per second", p.average,
                        pace_rate(p.average)));
  panel_line(TextFormat("slow %.1f ms, worst %.1f ms", p.slow, p.worst));
}

/**
 * @brief Write how much of the budget the work needs
 *
 * @param none
 * @return none
 */
static void draw_budget(void) {
  pace_t p = frametime_pace(&work);
  panel_line(TextFormat("work %.2f ms, %.0f%% of %.1f ms", p.average,
                        budget_share(p.average, RATE), budget_limit(RATE)));
  panel_line(TextFormat("slow work %.2f ms, worst %.2f ms", p.slow, p.worst));
}

/**
 * @brief Write the memory
 *
 * @param none
 * @return none
 */
static void draw_memory(void) {
  panel_line(TextFormat("memory %.1f MB at most", memuse_mb(memuse_peak())));
}

/**
 * @brief Write the parts of the last loading
 *
 * @param none
 * @return none
 */
static void draw_loading(void) {
  for (int i = 0; i < loading.count; ++i)
    panel_line(TextFormat("load %s %.1f ms", loading.name[i], loading.ms[i]));
}

/**
 * @brief Write the zones of the profiler
 *
 * @param none
 * @return none
 */
static void draw_zones(void) {
  for (int i = 0; i < prof_count(); ++i) {
    zone_t z = prof_zone(i);
    float ms = z.calls > 0 ? (float)(prof_own(&z) / z.calls) : 0.0f;
    panel_line(TextFormat("%s %.4f ms", z.name, ms));
  }
}

void meter_draw(void) {
  if (!shown)
    return;
  panel_begin(), draw_pace(), draw_budget();
  draw_memory(), draw_loading(), draw_zones();
}
```

```c
// tools/profile.c
#include "campaign.h"
#include "canvas.h"
#include "prof.h"
#include "replay.h"
#include "sprites.h"
#include "stopwatch.h"
#include "world.h"
#include <stdio.h>

// Level with the longest frames, counted from 0.
#define LEVEL 3
// Visits of an empty zone, to measure the profiler itself.
#define EMPTY 1000000

/**
 * @brief Play one step
 *
 * @param c command of the bot
 * @return milliseconds
 */
static double step(const cmd_t *c) {
  double start = watch_ms();
  sim_tick(replay_sim(), c);
  return watch_ms() - start;
}

/**
 * @brief Let the bot play a level and draw every step
 *
 * @param level number in the campaign
 * @param draw false plays without pictures
 * @return milliseconds for all steps, without the thinking of the bot
 */
static double play(int level, bool draw) {
  double total = 0.0;
  cmd_t c;
  for (bool ok = replay_load(level); ok && replay_think(&c);)
    total += step(&c), draw ? replay_draw(), canvas_wait() : (void)0;
  return total;
}

/**
 * @brief Own time of all zones together
 *
 * @param none
 * @return milliseconds
 */
static double all_own(void) {
  double all = 0.0;
  for (int i = 0; i < prof_count(); ++i)
    all += prof_zone(i).total - prof_zone(i).inner;
  return all;
}

/**
 * @brief Print one zone
 *
 * @param z zone
 * @param all own time of all zones
 * @return none
 */
static void print(zone_t z, double all) {
  double own = prof_own(&z), frames = replay_sim()->tick;
  printf("%-10s %6d %10.4f %10.4f %6.1f%%\n", z.name, z.calls, z.total / frames,
         own / frames, 100.0 * own / all);
}

/**
 * @brief Print all zones
 *
 * @param none
 * @return none
 */
static void report(void) {
  double all = all_own();
  puts("zone        calls      total        own   share");
  for (int i = 0; i < prof_count(); ++i)
    print(prof_zone(i), all);
}

/**
 * @brief Measure what one visit of a zone costs
 *
 * @param on true with the profiler switched on
 * @return nanoseconds
 */
static double cost(bool on) {
  prof_enable(on);
  double start = watch_ms();
  for (int i = 0; i < EMPTY; ++i)
    prof_begin("empty"), prof_end();
  return (watch_ms() - start) * 1000000.0 / EMPTY;
}

/**
 * @brief Compare the simulation with and without the profiler
 *
 * @param level number in the campaign
 * @return none
 */
static void compare(int level) {
  prof_enable(false);
  double off = play(level, false) / replay_sim()->tick;
  prof_enable(true);
  double on = play(level, false) / replay_sim()->tick;
  printf("one step: %.4f ms without, %.4f ms with the profiler\n", off, on);
  printf("one visit: %.1f ns off, %.1f ns on\n", cost(false), cost(true));
}

/**
 * @brief Profile the level with the longest frames
 *
 * @param none
 * @return 0 on success
 */
int main(void) {
  bool ok = canvas_open() && world_load() && sprites_load();
  ok = ok && replay_load(LEVEL), replay_draw(), canvas_wait();
  prof_enable(true), play(LEVEL, true);
  printf("%s, %d frames, milliseconds per frame\n", CAMPAIGN[LEVEL].name,
         replay_sim()->tick);
  return report(), compare(LEVEL), !ok;
}
```

```c
// tools/replay.c
#include "replay.h"
#include "bot.h"
#include "campaign.h"
#include "canvas.h"
#include "prof.h"
#include "rlgl.h"
#include "sprites.h"
#include "view.h"
#include "world.h"
#include <string.h>

// View angle of the game in degrees.
#define ANGLE 75.0f

// Level in play.
static sim_t sim;
// Player.
static bot_t bot;

bool replay_load(int level) {
  memset(&bot, 0, sizeof(bot));
  return sim_load(&sim, CAMPAIGN[level].file, 1);
}

bool replay_think(cmd_t *c) {
  bool on = sim.status == SIM_PLAYING && sim.tick < REPLAY_MAX;
  *c = on ? bot_think(&bot, &sim) : (cmd_t){0};
  return on;
}

sim_t *replay_sim(void) { return &sim; }

void replay_draw(void) {
  Camera3D c = view_camera(&sim, sim_eye(&sim), 1.0f, ANGLE);
  canvas_begin(c), prof_begin("walls");
  world_draw(&sim.level, c.position), rlDrawRenderBatchActive();
  prof_next("sprites"), sprites_draw(&sim, c.position);
  rlDrawRenderBatchActive(), prof_end();
  canvas_end();
}
```

```c
// tests/prof_test.c
#include "campaign.h"
#include "prof.h"
#include "sim.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Steps played by the last test.
#define TICKS 600

// Every place in this text begins another name.
static const char NAMES[] =
    "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
// Time on the clock of the tests.
static double time_now;
// Two copies of a level.
static sim_t with, without;

/**
 * @brief Clock that only moves when a test moves it
 *
 * @param none
 * @return milliseconds
 */
static double fake_clock(void) { return time_now; }

/**
 * @brief Begin a test with an empty profiler and the fake clock
 *
 * @param none
 * @return none
 */
static void reset(void) { prof_clock(fake_clock), prof_enable(true); }

/**
 * @brief Inner zones are subtracted from the own time
 *
 * @param none
 * @return none
 */
static void test_nested(void) {
  reset(), prof_begin("frame"), time_now += 2.0;
  prof_begin("walls"), time_now += 5.0, prof_next("sprites"), time_now += 3.0;
  prof_end(), time_now += 1.0, prof_end();
  zone_t f = prof_zone(0), w = prof_zone(1), s = prof_zone(2);
  assert(prof_count() == 3 && f.total == 11.0 && prof_own(&f) == 3.0);
  assert(prof_own(&w) == 5.0 && prof_own(&s) == 3.0);
}

/**
 * @brief The same name is the same zone, wherever its text is stored
 *
 * @param none
 * @return none
 */
static void test_same_name(void) {
  char other[] = "walls";
  reset(), prof_begin("walls"), time_now += 1.0, prof_end();
  prof_begin(other), time_now += 2.0, prof_end();
  zone_t z = prof_zone(0);
  assert(prof_count() == 1 && z.calls == 2 && z.total == 3.0);
}

/**
 * @brief Nothing is stored while the profiler is off
 *
 * @param none
 * @return none
 */
static void test_off(void) {
  prof_enable(false), prof_begin("walls"), prof_end();
  assert(prof_count() == 0);
  reset(), prof_end(), prof_begin("walls"), prof_end();
  assert(prof_count() == 1);
}

/**
 * @brief Open many zones inside each other
 *
 * @param n number of zones
 * @return none
 */
static void open_many(int n) {
  static char names[ZONE_MAX + 8][8];
  for (int i = 0; i < n; ++i)
    snprintf(names[i], sizeof(names[i]), "z%d", i), prof_begin(names[i]);
}

/**
 * @brief Too many zones, too deep: nothing breaks and the outer time is right
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  reset(), prof_begin("outer"), open_many(ZONE_MAX + 8), time_now += 4.0;
  for (int i = 0; i < ZONE_MAX + 9; ++i)
    prof_end();
  assert(prof_count() <= ZONE_MAX && prof_zone(0).total == 4.0);
}

/**
 * @brief More names than places: the first ones stay, the rest is dropped
 *
 * @param none
 * @return none
 */
static void test_many(void) {
  reset();
  for (int i = 0; i < ZONE_MAX + 8; ++i)
    prof_begin(NAMES + i), prof_end();
  assert(prof_count() == ZONE_MAX && prof_zone(0).calls == 1);
}

/**
 * @brief Play some steps
 *
 * @param s simulation
 * @param on true with the profiler
 * @return none
 */
static void play(sim_t *s, bool on) {
  prof_enable(on);
  assert(sim_load(s, CAMPAIGN[0].file, 1));
  for (int i = 0; i < TICKS; ++i)
    sim_tick(s, &(cmd_t){.forward = 1.0f, .turn = 0.02f, .fire = true});
}

/**
 * @brief The profiler does not change the game, and sees every step
 *
 * @param none
 * @return none
 */
static void test_sim(void) {
  play(&without, false), play(&with, true);
  assert(memcmp(&with, &without, sizeof(with)) == 0);
  zone_t z = prof_zone(0);
  assert(strcmp(z.name, "step") == 0 && z.calls == with.tick);
  assert(prof_count() == 7);
}

int main(void) {
  test_nested(), test_same_name(), test_off(), test_full(), test_many();
  test_sim();
  puts("profiler: every test passed");
  return 0;
}
```

In the `Makefile` `build/profile` joins the measuring tools:

```make
MEASURE := build/frames build/memory build/loadtime \
  build/shares build/profile
```

## Build and run

```sh
make run
make test
make measure
```

With `F3` the panel now lists the zones, with their own time per visit. Start a level with many enemies, shoot around, and watch which numbers move. `make test` adds:

```text
profiler: every test passed
```

If only the profile interests you, run `./build/profile` after `make measure`.

```sh
clang-format -i src/*.c src/*.h tests/*.c tools/*.c tools/*.h
```

## Line by line

### `prof_enable` and `prof_clock`

`prof_enable` switches the profiler and forgets all zones. `prof_clock` replaces the clock. `now` is a pointer to a function: normally `watch_ms`, in a test a function that returns whatever the test wants.

### `find`

It searches the list for a name. First it compares the addresses, which is fast, and then the letters. A new name gets the next free place. With 32 zones the list is full and `find` returns `NULL`, which means "do not count this one".

### `prof_begin` and `prof_end`

The open zones form a stack. `prof_begin("frame")` puts the first one on it, `prof_begin("walls")` the second. `prof_end` takes off the last one, so it needs no name. At most 16 zones can be open. Deeper ones are counted in `depth` but not stored, so that every `prof_end` still finds its partner.

### `add`

It gives the time to two zones. For the walls it adds 5 to `total`. For the zone below on the stack, the frame, it adds 5 to `inner`.

### `prof_next`, `prof_count`, `prof_zone` and `prof_own`

`prof_next` ends one zone and begins its neighbor. The next two hand out the list. `prof_own` subtracts: 11 - 8 = 3.

### `act` and `sim_tick` in `sim.c`

The step does the same work in the same order as before. `act` puts a zone around each part, and `sim_tick` puts the zone "step" around everything. The profiler only watches. It never changes a number of the simulation, and a test proves it.

### `draw_level` in `game.c` and `replay_draw` in the tools

Zones around walls, sprites and status bar. In the tool the list of drawing orders is sent at the end of each zone. Otherwise raylib would send the walls later, and the sprites would get the bill.

### `draw_zones` and `meter_toggle` in `meter.c`

`draw_zones` divides the own time by the visits. `meter_toggle` switches panel and profiler together.

### `tools/profile.c`

`step` measures one step, `play` a whole level. `all_own` adds up the own times, `print` and `report` show the table. `cost` enters an empty zone a million times: if that takes 53.8 ms, one visit costs 53.8 ns. `compare` plays the same level without and with the profiler.

## Under the hood

- **Two kinds of profilers.** Ours marks places that we chose. The other kind looks at the program a thousand times per second and notes where it is at that moment. On a Mac the command `sample` does that, without any change to the code. I tried it on `build/frames`: most of its notes said "waiting", because the tool waits for the graphics card. It is great for programs you do not know. Zones are better when you want numbers per frame.
- **Why do zones not look into world_draw?** It handles thousands of corners per frame, each in a few nanoseconds. A zone around every corner would cost more than the corner.
- **Processor time only.** The time of the graphics card is not in this table. For that, look at the column "card" in `0xE3`.
- **Bytes stay the same.** The sizes of `sim_t` and the save files do not change, because the profiler keeps its data to itself.

## Testing

`tests/prof_test.c` opens no window. Its clock only moves when the test moves it, so every result is exact. It checks:

- the frame from above: total 11, own times 3, 5 and 3
- the same name is the same zone, even when its text is stored twice
- switched off, nothing is stored; an end without a beginning does no harm
- too many zones and too many levels break nothing, and the outer time stays right
- 600 steps with and without the profiler lead to exactly the same bytes in `sim_t`

I broke it twice. Without the subtraction of inner zones the first check failed. When I removed the call that picks up items together with its zone, the last one noticed that a zone was missing.

## Common mistakes

- **Optimizing before profiling.** You would probably improve the wrong thing.
- **Reading total times as own times.** The outermost zone always looks guilty.
- **Forgetting `prof_end`.** Every zone after that lies inside the open one. Look out for a `return` in the middle.
- **Too many small zones.** You measure the profiler.
- **Profiling one frame.** Profile thousands and divide.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Your guess is written down, and you compared it with the table.
- You can calculate the own time of a zone from its total and inner times.
- You can say how much we could gain at most by speeding up the sprites.
- The panel shows zones on your computer.

## Exercises

1. A zone has a total of 9 ms and two inner zones of 2 and 4 ms. What is its own time?
2. A part has a share of 20%, and you make it four times faster. How much of the whole time do you save?
3. Add a zone "bot" to `tools/profile.c` around `replay_think`. How expensive is a computer player?
4. Print the zones sorted by own time.

## Answers

1. 9 - 2 - 4 = 3 ms.
2. A quarter of 20% remains, 5%. You save 15%.
3. `replay_think` is called in the head of the loop in `play`. Write a small function that opens the zone, calls it, closes the zone and returns the answer.
4. Copy the zones into an array with `prof_zone` and sort it with `qsort`, larger own time first.

## What you learned

- A profile replaces guessing.
- Own time shows who does the work, total time shows who asked for it.
- The gain is limited by the share.
- Measuring costs time, so measure large things and switch it off afterwards.
- Our hot spot is the drawing of walls that never move.

## Next

[Lesson 0xE5 - Optimization](chapter-0xE5-optimization.md): now we know what to improve, and how to notice if it goes wrong.
