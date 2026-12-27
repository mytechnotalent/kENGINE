# Lesson 0xC5 - Level Five

> **Before you start:** [Lesson 0xC4 - Level Four](chapter-0xC4-level-four.md)
>
> **Goal:** the game gets sounds, and a second player. The bot is a piece of code that plays like you: it sees the level, sends commands, collects, fights and leaves. A test lets it finish levels one to five on all three difficulties. The fifth level, the Pit, is the largest of the campaign.
>
> **Files:** [`lessons/0xC5-level-five/`](../lessons/0xC5-level-five/)

Controls: `WASD` walk, mouse or `Left` / `Right` turns, left click or `Left Ctrl` fires, `1` to `4` choose a weapon, `E` uses doors and lifts, `B` lets the bot play and takes over again, `F1` `F2` `F3` choose the difficulty, `N` changes the map, `R` starts again, `Esc` quits.

By the end you will be able to explain how events become sounds, how a bot decides where to go, and what a bot can prove about a level and what it cannot.

## What you need

- Lesson `0xC4` (level four) finished
- Lesson `0xAE` for playing sounds
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| bot | a program that plays the game with the commands of a player |
| bit | one yes or no inside a number |
| synthesized | computed from waves, not recorded |
| queue | a waiting line: first in, first out |
| target | the cell the bot walks to |
| deterministic | the same input always gives the same result |
| strafe | to walk sideways while looking ahead |
| proof run | a complete game played by a test |

## The Pit, room by room

```
############################################
##############................##############
##############..w...........Y.##############
##############.......G........##############
##############................##############
##############.............w..##############
##############+..............s##############
#####################2######################
##########s......................+##########
##########.G....................G.##########
##########........................##########
#+.......#....________________....#n.......#
#..w.....#...._h____________h_....#......U.#
#........#....________________....#..G.....#
#.....i..#...._______b________....#........#
#........#....________________....#........#
#.............________r_______....1....b...#
#........#....________________....#........#
#........#....____________b___....#......w.#
#.R..i...#....________________....#........#
#.......s#....__h_____________....#+......a#
##########....________________....####Z#####
#........3........................####?#####
#......G.#..+..................i..##.....###
#........#.......................n##.....###
#..b.....############.##############.L.r.###
#........############D##############..a..###
#.....w..##########......###################
#+......n##########.S..C.###################
####X##############..P...###################
###################s....n###################
############################################
```

44 x 32 cells, 773 open, 20 enemies and 24 items. The level is a wheel. The arena is the hub, and four rooms lie around it:

- **Start room** (6 x 4) with shotgun and chaingun. You need both, and the level does not pretend otherwise.
- **Arena** (24 x 17) with the **pit** (16 x 11), half a unit deep. Brutes and hounds are in the pit, gunners stand on the rim. In the pit you are close to the biters. On the rim everybody can see you.
- **Red key room** (8 x 10) in the west. Its entrance is open.
- **Blue key room** (8 x 10) in the east, behind the red door.
- **Yellow key room** (16 x 6) in the north, behind the blue door.
- **Last room** (8 x 7) in the south-west, behind the yellow door, with the metal plate of the exit.
- **Secret room** (5 x 4) below the blue key room, with the launcher and rockets.

West, east, north, south-west: every key sends you to the other side. The walk is 35 + 46 + 45 + 51 = 177 cells or 35.4 seconds, and you cross the arena four times. Each time it is emptier. That is the reward: you feel the level becoming yours.

## From events to sounds

The simulation makes no sound. It sets a bit in `events` for each thing that happens: `EV_SHOT` is 1, `EV_EMPTY` 2, `EV_HIT` 4, and so on, each twice the last. Several can be set in one step. A shot that kills gives 1 + 4 + 8 = 13.

`audio_events` looks at the bits one by one. The files stand in the same order as the bits. `EV_DOOR` is 64, the seventh bit. Shifting 64 to the right by 6 gives 1, and that place in the list holds `door.ogg`. For a shot, the weapon chooses the file.

The sounds are synthesized. The script `assets/sfx/build.sh` makes them with the program `sox`.

## How the bot thinks

The bot gets the whole `sim_t` to read. The compiler stops it from changing anything, because the pointer is `const`. It returns one `cmd_t`, like your keyboard. So it has your speed, your weapons and your cooldowns, and it can turn at most 0.07 radians per step, about 4 radians per second.

Each step it asks one question first: **do I see an enemy?**

If yes, it fights the nearest one. It turns, fires when the aim is good, walks sideways and changes direction every 45 steps. Closer than 4 units it steps back. For big enemies it takes the launcher, close by the shotgun, and otherwise the chaingun or pistol.

If no, it travels. A search from its own cell measures the way to every other cell. It respects locked doors, ledges and lifts. Then it picks the nearest target from the first list that has one:

1. items that help it now
2. living enemies
3. the exit, and the teleporter

Keys are items, so the bot needs no plan for them. When it has the red key, the red door becomes passable, new items come into reach, and it goes on. It leaves only when nothing useful and nobody alive can be reached.

## The bot that waited for a chaingun

An early bot stood still in this level. It wanted every weapon it saw. It already owned a chaingun and had 200 bullets, the cap. So the chaingun on the floor could not be taken, it stayed the nearest wanted item, and the bot stood on it.

We put that rule back to measure it. When the bot carries its gear from level to level, it stops at (23.5, 28.5), in the start room of level five, on all three difficulties. After ten minutes it still has not met one enemy.

The rule is now: a weapon is only wanted if you do not own it. The general lesson is that `wanted` in the bot and `give` in `item.c` must agree on what is useful.

## The code

```c
// src/audio.h
#ifndef AUDIO_H
#define AUDIO_H

#include <stdbool.h>

/**
 * @brief Open the sound device and load every sound
 *
 * @param none
 * @return true when every file was found
 */
bool audio_load(void);

/**
 * @brief Free the sounds and close the device
 *
 * @param none
 * @return none
 */
void audio_unload(void);

/**
 * @brief Set the volume of every sound
 *
 * @param volume 0 to 10
 * @return none
 */
void audio_volume(int volume);

/**
 * @brief Play a sound for every event of one step
 *
 * @param events event_t bits
 * @param weapon weapon in hand, chooses the sound of a shot
 * @return none
 */
void audio_events(unsigned events, int weapon);

/**
 * @brief Play the click of a menu
 *
 * @param none
 * @return none
 */
void audio_click(void);

#endif // AUDIO_H
```

```c
// src/audio.c
#include "audio.h"
#include "raylib.h"

// Number of sounds: four weapons, ten events and the menu click.
#define SOUNDS 15
// First sound that belongs to an event.
#define FIRST_EVENT 4
// Sound of the menu.
#define CLICK 14

// Files. From FIRST_EVENT on, in the order of the event_t bits after EV_SHOT.
static const char *const FILES[SOUNDS] = {
    "assets/sfx/pistol.ogg",   "assets/sfx/shotgun.ogg",
    "assets/sfx/chaingun.ogg", "assets/sfx/launcher.ogg",
    "assets/sfx/empty.ogg",    "assets/sfx/hit.ogg",
    "assets/sfx/kill.ogg",     "assets/sfx/hurt.ogg",
    "assets/sfx/pickup.ogg",   "assets/sfx/door.ogg",
    "assets/sfx/denied.ogg",   "assets/sfx/boom.ogg",
    "assets/sfx/secret.ogg",   "assets/sfx/teleport.ogg",
    "assets/sfx/click.ogg"};
// Loaded sounds.
static Sound sounds[SOUNDS];

bool audio_load(void) {
  bool ok = true;
  InitAudioDevice();
  for (int i = 0; i < SOUNDS; ++i)
    sounds[i] = LoadSound(FILES[i]), ok = ok && IsSoundValid(sounds[i]);
  return ok;
}

void audio_unload(void) {
  for (int i = 0; i < SOUNDS; ++i)
    UnloadSound(sounds[i]);
  CloseAudioDevice();
}

void audio_volume(int volume) {
  for (int i = 0; i < SOUNDS; ++i)
    SetSoundVolume(sounds[i], (float)volume / 10.0f);
}

void audio_events(unsigned events, int weapon) {
  if (events & 1u)
    PlaySound(sounds[weapon]);
  for (int i = FIRST_EVENT; i < CLICK; ++i)
    if (events >> (i - FIRST_EVENT + 1) & 1u)
      PlaySound(sounds[i]);
}

void audio_click(void) { PlaySound(sounds[CLICK]); }
```

```c
// src/bot.h
#ifndef BOT_H
#define BOT_H

#include "sim.h"

/**
 * @brief What the bot remembers between steps
 */
typedef struct {
  int dist[MAP_MAX]; // Steps from the player to every cell, -1 unreachable.
  int from[MAP_MAX]; // Cell before each cell on the way.
  int target;        // Cell the bot walks to, -1 for none.
  bool ready;        // True after the first search.
} bot_t;

/**
 * @brief Decide the next command
 *
 * The bot reads the simulation and never changes it. It takes useful items,
 * fights what it sees, and leaves when nothing else can be reached.
 *
 * @param b bot, all zero at the start of a level
 * @param s simulation
 * @return command for one step
 */
cmd_t bot_think(bot_t *b, const sim_t *s);

#endif // BOT_H
```

```c
// src/bot.c
#include "bot.h"
#include "raymath.h"
#include <math.h>
#include <stddef.h>

// Fastest turn per step in radians, about four radians per second.
#define TURN_MAX 0.07f
// Aim error that still counts as on target, in radians.
#define AIM_OK 0.05f
// Steps between two decisions about where to walk.
#define THINK_TICKS 10
// Height of an enemy's chest above its feet.
#define CHEST 0.9f

// Neighbor steps.
static const int DIRS[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
// Queue of cells for the search.
static int queue[MAP_MAX];

/**
 * @brief First line action that works on a sector tag
 *
 * @param s simulation
 * @param tag sector tag
 * @return special, SP_NONE for tag 0 or no line
 */
static int action_for(const sim_t *s, int tag) {
  for (int i = 0; tag != 0 && i < s->level.map.line_count; ++i)
    if (s->level.map.lines[i].tag == tag &&
        s->level.map.lines[i].special != SP_TELEPORT)
      return s->level.map.lines[i].special;
  return SP_NONE;
}

/**
 * @brief Whether the player holds what a door asks for
 *
 * @param s simulation
 * @param special line action
 * @return false only for a locked door without its key
 */
static bool unlocked(const sim_t *s, int special) {
  int key = special - SP_DOOR_RED;
  return key < 0 || key > 2 || s->player.keys[key];
}

/**
 * @brief Whether the bot can get from one cell to the next
 *
 * @param s simulation
 * @param a cell index
 * @param b neighbor cell index
 * @return true when doors, keys, steps and lifts allow it
 */
static bool passable(const sim_t *s, int a, int b) {
  const tiled_map_t *m = &s->level.map;
  sector_def_t x = m->defs[m->cells[a]], y = m->defs[m->cells[b]];
  int do_a = action_for(s, x.tag), do_b = action_for(s, y.tag);
  bool lift = do_a == SP_LIFT || do_b == SP_LIFT;
  return m->cells[b] != 0 && unlocked(s, do_b) &&
         (lift || y.floor - x.floor <= STEP_UP);
}

/**
 * @brief Reach the free neighbors of one cell
 *
 * @param b bot
 * @param s simulation
 * @param c cell index
 * @param tail end of the queue, updated
 * @return none
 */
static void spread(bot_t *b, const sim_t *s, int c, int *tail) {
  int w = s->level.map.width, n = w * s->level.map.height;
  for (int d = 0; d < 4; ++d) {
    int to = c + DIRS[d][0] + DIRS[d][1] * w;
    if (to >= 0 && to < n && b->dist[to] < 0 && passable(s, c, to))
      b->dist[to] = b->dist[c] + 1, b->from[to] = c, queue[(*tail)++] = to;
  }
}

/**
 * @brief Cell index of a point
 *
 * @param s simulation
 * @param p point
 * @return cell index
 */
static int cell_of(const sim_t *s, Vector2 p) {
  return (int)p.y * s->level.map.width + (int)p.x;
}

/**
 * @brief Measure the way to every cell
 *
 * @param b bot
 * @param s simulation
 * @return none
 */
static void explore(bot_t *b, const sim_t *s) {
  int head = 0, tail = 1, start = cell_of(s, s->player.pos);
  for (int i = 0; i < MAP_MAX; ++i)
    b->dist[i] = -1;
  b->dist[start] = 0, queue[0] = start, b->target = -1, b->ready = true;
  while (head < tail)
    spread(b, s, queue[head++], &tail);
}

/**
 * @brief Whether a medkit or armor would help now
 *
 * @param h health
 * @param k item kind
 * @return true when it is worth the walk, false for any other kind
 */
static bool hurting(const health_t *h, kind_t k) {
  if (k == K_MEDKIT)
    return h->hp < HEALTH_MAX - 20.0f;
  return k == K_ARMOR && h->armor < ARMOR_MAX;
}

/**
 * @brief Whether an item would help now
 *
 * @param p player
 * @param k item kind
 * @return true when it is worth the walk
 */
static bool wanted(const player_t *p, kind_t k) {
  if (k >= K_SHOTGUN && k <= K_LAUNCHER)
    return !p->owned[WEAPON_SHOTGUN + k - K_SHOTGUN];
  if (k >= K_BULLETS && k <= K_ROCKETS)
    return p->ammo[k - K_BULLETS] < AMMO_MAX[k - K_BULLETS];
  return k <= K_ARMOR ? hurting(&p->health, k) : kind_is_item(k);
}

/**
 * @brief Walk to a cell when it is closer than the target so far
 *
 * @param b bot
 * @param cell cell index
 * @return none
 */
static void offer(bot_t *b, int cell) {
  if (b->dist[cell] >= 0 &&
      (b->target < 0 || b->dist[cell] < b->dist[b->target]))
    b->target = cell;
}

/**
 * @brief Offer every wanted item, or every living enemy
 *
 * @param b bot
 * @param s simulation
 * @param items true for items, false for enemies
 * @return none
 */
static void offer_things(bot_t *b, const sim_t *s, bool items) {
  for (const ent_t *e = s->ents; e < s->ents + ENT_MAX; ++e)
    if (items ? wanted(&s->player, e->kind)
              : kind_is_enemy(e->kind) && !e->dead)
      offer(b, cell_of(s, e->pos));
}

/**
 * @brief Offer the cells with lines of one action
 *
 * @param b bot
 * @param s simulation
 * @param special line action
 * @return none
 */
static void offer_lines(bot_t *b, const sim_t *s, int special) {
  for (int i = 0; i < s->level.map.line_count; ++i) {
    linedef_t l = s->level.map.lines[i];
    if (l.special == special)
      offer(b, cell_of(s, Vector2Lerp(l.a, l.b, 0.5f)));
  }
}

/**
 * @brief Choose where to walk: items, enemies, exit, teleporter
 *
 * @param b bot
 * @param s simulation
 * @return none
 */
static void choose(bot_t *b, const sim_t *s) {
  offer_things(b, s, true);
  if (b->target < 0)
    offer_things(b, s, false);
  if (b->target < 0)
    offer_lines(b, s, SP_EXIT), offer_lines(b, s, SP_TELEPORT);
}

/**
 * @brief Distance from the player to a thing on the map
 *
 * @param s simulation
 * @param e thing
 * @return distance
 */
static float range_to(const sim_t *s, const ent_t *e) {
  return Vector2Distance(e->pos, s->player.pos);
}

/**
 * @brief Whether a thing is a living enemy with nothing in between
 *
 * @param s simulation
 * @param e thing
 * @return true when the bot can shoot at it
 */
static bool in_sight(const sim_t *s, const ent_t *e) {
  Vector3 chest = {e->pos.x, e->z + CHEST, e->pos.y};
  return kind_is_enemy(e->kind) && !e->dead &&
         level_sees(&s->level, sim_eye(s), chest);
}

/**
 * @brief Nearest living enemy in plain sight
 *
 * @param s simulation
 * @return enemy, or NULL
 */
static const ent_t *threat(const sim_t *s) {
  const ent_t *best = NULL;
  for (const ent_t *e = s->ents; e < s->ents + ENT_MAX; ++e)
    if (in_sight(s, e) && (best == NULL || range_to(s, e) < range_to(s, best)))
      best = e;
  return best;
}

/**
 * @brief Shortest signed turn from one angle to another
 *
 * @param from angle in radians
 * @param to angle in radians
 * @return turn between -PI and PI
 */
static float turn_to(float from, float to) {
  return remainderf(to - from, 2.0f * PI);
}

/**
 * @brief Turn toward a point as fast as allowed
 *
 * @param s simulation
 * @param c command to fill
 * @param at point, y is height
 * @return angle that was missing before the turn
 */
static float face(const sim_t *s, cmd_t *c, Vector3 at) {
  Vector3 d = Vector3Subtract(at, sim_eye(s));
  float yaw = turn_to(s->player.yaw, atan2f(d.x, -d.z));
  float pitch = atan2f(d.y, hypotf(d.x, d.z)) - s->player.pitch;
  c->turn = Clamp(yaw, -TURN_MAX, TURN_MAX);
  c->tilt = Clamp(pitch, -TURN_MAX, TURN_MAX);
  return fmaxf(fabsf(yaw), fabsf(pitch));
}

/**
 * @brief Walk toward a point, whatever the view direction
 *
 * @param s simulation
 * @param c command to fill
 * @param to point on the map
 * @return none
 */
static void walk_to(const sim_t *s, cmd_t *c, Vector2 to) {
  Vector2 d = Vector2Subtract(to, s->player.pos);
  float slow = fminf(1.0f, Vector2Length(d) / 0.08f);
  d = Vector2Rotate(Vector2Scale(Vector2Normalize(d), slow), -s->player.yaw);
  c->strafe = d.x, c->forward = -d.y;
}

/**
 * @brief Pick a weapon for a distance
 *
 * @param p player
 * @param k enemy kind
 * @param d distance in units
 * @return weapon number from 1
 */
static int weapon_for(const player_t *p, kind_t k, float d) {
  bool big = k == K_BOSS || k == K_BRUTE || k == K_WARLOCK;
  if (big && p->owned[WEAPON_LAUNCHER] && p->ammo[AMMO_ROCKETS] > 0 && d > 3)
    return WEAPON_LAUNCHER + 1;
  if (p->owned[WEAPON_SHOTGUN] && p->ammo[AMMO_SHELLS] > 0 && d < 8)
    return WEAPON_SHOTGUN + 1;
  return p->owned[WEAPON_CHAINGUN] ? WEAPON_CHAINGUN + 1 : WEAPON_PISTOL + 1;
}

/**
 * @brief Aim at an enemy, fire, and step from side to side
 *
 * @param s simulation
 * @param c command to fill
 * @param e enemy
 * @return none
 */
static void fight(const sim_t *s, cmd_t *c, const ent_t *e) {
  Vector3 at = {e->pos.x, e->z + KINDS[e->kind].height * 0.6f, e->pos.y};
  float d = range_to(s, e);
  c->weapon = weapon_for(&s->player, e->kind, d);
  c->fire = face(s, c, at) < AIM_OK + 0.2f / fmaxf(d, 1.0f);
  c->strafe = s->tick / 45 % 2 == 0 ? 1.0f : -1.0f;
  c->forward = d < 4.0f ? -0.7f : 0.0f;
}

/**
 * @brief First cell on the way to the target
 *
 * @param b bot
 * @param here cell of the player
 * @return cell index
 */
static int next_step(const bot_t *b, int here) {
  int c = b->target < 0 ? here : b->target;
  while (c != here && b->from[c] != here)
    c = b->from[c];
  return c;
}

/**
 * @brief Walk one step along the way, using doors and lifts
 *
 * @param b bot
 * @param s simulation
 * @param c command to fill
 * @return none
 */
static void travel(const bot_t *b, const sim_t *s, cmd_t *c) {
  int w = s->level.map.width, n = next_step(b, cell_of(s, s->player.pos));
  Vector2 to = {(float)(n % w) + 0.5f, (float)(n / w) + 0.5f};
  Vector3 at = {to.x, sim_eye(s).y, to.y};
  bool open = level_fits(&s->level, to, s->player.z, 0.3f, PLAYER_HEIGHT);
  walk_to(s, c, to);
  c->use = face(s, c, at) < 0.2f && !open && s->tick % 20 == 0;
}

/**
 * @brief Whether it is time to look for a new target
 *
 * @param b bot
 * @param s simulation
 * @return true at first, every THINK_TICKS steps, and in every new cell
 */
static bool stale(const bot_t *b, const sim_t *s) {
  return !b->ready || s->tick % THINK_TICKS == 0 ||
         b->dist[cell_of(s, s->player.pos)] != 0;
}

cmd_t bot_think(bot_t *b, const sim_t *s) {
  cmd_t c = {0};
  if (stale(b, s))
    explore(b, s), choose(b, s);
  threat(s) != NULL ? fight(s, &c, threat(s)) : travel(b, s, &c);
  return c;
}
```

```c
// src/game.c
#include "game.h"
#include "audio.h"
#include "bot.h"
#include "campaign.h"
#include "hud.h"
#include "sim.h"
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
// Levels so far. The game starts with the last one.
#define LEVELS 5
// Vertical view angle in degrees.
#define VIEW_ANGLE 70.0f
// Turning speed with the arrow keys, in radians per second.
#define KEY_TURN 2.7f
// Volume of the sounds, 0 to 10.
#define VOLUME 7
// Turn per pixel of mouse movement, in radians.
#define MOUSE_TURN 0.0025f

// Texts at the end of a level.
#define COUNTS "kills %d of %d   items %d of %d   secrets %d of %d"
#define KEYS "R: again   N: next map   F1 F2 F3: difficulty   B: bot"

// Level in play.
static sim_t sim;
// Its place in the campaign, from 0.
static int level = LEVELS - 1;
// 0 easy, 1 normal, 2 hard.
static int skill = 1;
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
 * @brief Load the level and start the clock
 *
 * @param none
 * @return false when the map cannot be read
 */
static bool enter_level(void) {
  bool ok = sim_load(&sim, CAMPAIGN[level].file, skill);
  ticker_init(&ticker, SIM_DT);
  pending = (cmd_t){0}, last_eye = sim_eye(&sim), bot = (bot_t){0};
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
 * @brief Choose the difficulty with F1, F2 and F3
 *
 * @param none
 * @return true when one of the keys went down
 */
static bool read_skill(void) {
  for (int i = 0; i < 3; ++i)
    if (IsKeyPressed(KEY_F1 + i))
      return skill = i, true;
  return false;
}

/**
 * @brief B hands over to the bot, R starts again, N is the next map
 *
 * @param none
 * @return false when the map cannot be read
 */
static bool read_keys(void) {
  bool next = IsKeyPressed(KEY_N), again = IsKeyPressed(KEY_R);
  watching = watching != IsKeyPressed(KEY_B);
  if (next)
    level = (level + 1) % LEVELS;
  return !(read_skill() || next || again) || enter_level();
}

/**
 * @brief Run the steps this frame owes
 *
 * @param none
 * @return false when the map cannot be read
 */
static bool update(void) {
  collect_input();
  for (int n = ticker_update(&ticker, GetFrameTime(), MAX_TICKS); n > 0; --n)
    step();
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
 * @brief Draw the counters, and the keys that go on
 *
 * @param t counters
 * @return none
 */
static void draw_counts(const tally_t *t) {
  const char *text = TextFormat(COUNTS, t->kills, t->enemies, t->items,
                                t->item_total, t->secrets, t->secret_total);
  draw_center(HEIGHT / 2 - 20, text, RAYWHITE);
  draw_center(HEIGHT / 2 + 20, KEYS, RAYWHITE);
}

/**
 * @brief Draw how the level ended and after what time
 *
 * @param end words before the name of the level
 * @return none
 */
static void draw_head(const char *end) {
  float seconds = (float)sim.tick * SIM_DT;
  const char *name = CAMPAIGN[level].name;
  draw_center(HEIGHT / 2 - 60, TextFormat("%s %s: %.1f s", end, name, seconds),
              GOLD);
}

/**
 * @brief Draw the result at the exit, or after a death
 *
 * @param none
 * @return none
 */
static void draw_result(void) {
  if (sim.status == SIM_PLAYING)
    return;
  draw_head(sim.status == SIM_DEAD ? "You died in" : "Finished");
  draw_counts(&sim.tally);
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
  draw_result();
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

## Build and run

```sh
cd lessons/0xC5-level-five
make run
```

Play first. Then press `B` and watch the bot, and press `B` again to take over where it stands.

## Line by line

### `audio.c`

- `audio_load` opens the sound device and loads 15 files. `audio_unload` frees them.
- `audio_volume` takes 0 to 10: 7 becomes 0.7.
- `audio_events` plays the sounds of one step. `audio_click` waits for the menus in `0xC9`.

### `bot.c`: the map

- `action_for` finds out what a tagged sector is: door, locked door or lift.
- `unlocked` asks for the key. `passable` says whether one cell leads to the next.
- `spread` puts the free neighbors of a cell into the queue, one step farther. `explore` starts at the bot and runs until the queue is empty.
- `cell_of` turns (20.5, 28.5) into 28 * 44 + 20 = 1252 on this map.

### `bot.c`: the choice

- `hurting` wants a medkit below 80 health and armor below 100. `wanted` covers all items.
- `offer` keeps the nearest cell so far. `offer_things` and `offer_lines` offer items, enemies, exits and teleporters. `choose` goes through the three lists.

### `bot.c`: the hands

- `range_to`, `in_sight` and `threat` find the nearest visible enemy.
- `turn_to` takes the short way round. From 3 radians to -3 it is 0.28, not -6.
- `face` turns toward a point and answers how far off the aim was.
- `walk_to` moves in any direction, whatever the view. It slows down near the point, so it does not swing around it.
- `weapon_for` picks the weapon. `fight` fires when the error is below 0.05 + 0.2 / distance. At 4 units that is 0.1 radians.
- `next_step` follows the way back from the target to the first cell. `travel` walks there and uses what is closed.
- `stale` asks for a new search when there has been none yet, every 10 steps, and when the bot has reached another cell. `explore` sets `ready`, which means: the memory holds a real search now. `bot_think` puts it all together.

### `game.c`

- `step` asks the bot in every step, even while you play, and sends its command only when `watching` is set. So its map is fresh when you press `B`, and it takes over at once.
- `load_files` loads sounds and pictures. `start` opens the window first.
- `enter_level` clears the bot for a new level. `read_keys` handles `B`.
- `axis`, `read_weapon`, `collect_hands`, `collect_input`, `read_skill`, `update`, `draw_center`, `draw_counts`, `draw_head`, `draw_result`, `draw` and `game_run` are those of `0xC4`.

## Under the hood

- **Why it is fast.** The bot plays five levels on three difficulties, more than 17 minutes of game time. On the Mac this chapter was written on, the whole test takes 0.4 seconds. Without a window nothing waits for the screen.
- **What it proves.** The levels can be won with a pistol and what lies around. If somebody moves a key or makes the grunts too strong, the test fails.
- **What it does not prove.** That the level is fun, or that you can find the way. The bot sees every item through the walls. You do not.
- **Deterministic.** There is one seed and no clock inside the simulation. Two runs give the same end, down to the last digit of the position.

## Testing

`make test` runs `tests/level_five_test.c`. The bot starts every level like a new player:

```
The Gatehouse skill 0   24.7 s  health  92  kills  8 of  8
The Gatehouse skill 1   28.8 s  health 100  kills  8 of  8
The Gatehouse skill 2   26.0 s  health  91  kills  8 of  8
The Cisterns  skill 0   54.6 s  health 100  kills 13 of 13
The Cisterns  skill 1   52.6 s  health 100  kills 13 of 13
The Cisterns  skill 2   54.1 s  health 100  kills 13 of 13
The Foundry   skill 0   66.7 s  health  95  kills 16 of 16
The Foundry   skill 1   66.6 s  health  83  kills 16 of 16
The Foundry   skill 2   74.5 s  health  79  kills 16 of 16
The Archive   skill 0   82.9 s  health  84  kills 16 of 16
The Archive   skill 1   90.2 s  health  95  kills 16 of 16
The Archive   skill 2  115.7 s  health  98  kills 16 of 16
The Pit       skill 0   95.2 s  health  94  kills 20 of 20
The Pit       skill 1   99.9 s  health  86  kills 20 of 20
The Pit       skill 2  105.7 s  health  84  kills 20 of 20
level five: all tests passed
```

The other tests check that the same level played twice is the same game, that a fresh bot can start at any step from 0 to 24, that the bot stays within the limits of a player, that thinking changes nothing, and that it ignores a weapon it owns and a medkit it does not need.

`audio.c` has no test, because a test should not need a sound device. The program was started in a hidden window with volume 0, and all 15 files loaded.

We tried three broken versions. With the old greedy rule `test_useful_only` fails. With grunts that do 60 damage in place of 6, the bot dies and `test_five_levels` fails. Without the question for `ready`, `test_late_start` never ends, and we had to stop it by hand.

## Common mistakes

- **A bot with special powers.** If it moves faster than a player, it proves nothing.
- **Playing sounds inside the simulation.** Then the test needs a sound card.
- **Wanting what cannot be taken.** The bot stands still, as you have read.
- **Reading a memory that is still empty.** Our first bot searched only at steps that divide by 10. Woken for the first time at step 13, it followed a way that did not exist, and `next_step` ran in a circle forever. We met this when a test program froze. The field `ready` is the cure.
- **Trusting only the bot.** Play the level yourself too.

## Checkpoint

- Every shot, door and item has a sound.
- With `B` the bot leaves the start room and opens the way to all three keys.
- `make test` prints 15 finished levels.

## Exercises

1. Which events are set when `events` is 40?
2. How long does the bot need to turn half a circle?
3. The Pit takes 177 cells of walking. What part of its 99.9 seconds on normal is that?
4. Let the bot skip enemies: take the second list out of `choose`. What changes?

## Answers

1. 40 = 32 + 8, an item was taken and an enemy died.
2. 3.14 / 0.07 = 45 steps, 0.75 seconds.
3. 35.4 / 99.9 = 0.35. The rest is fighting and collecting.
4. It walks to the exit as soon as it can be reached. It still fights what it sees, so it is not a peaceful bot.

## What you learned

- Events keep sound out of the simulation.
- A bot that uses commands plays by the same rules as you.
- Keys need no plan if doors become passable with them.
- A proof run shows in a moment that a level can be won.

## Next

[Lesson 0xC6 - Level Six](chapter-0xC6-level-six.md): the Warden, 900 health and a locked exit.
