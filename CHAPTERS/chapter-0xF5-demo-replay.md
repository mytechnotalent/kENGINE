# Lesson 0xF5 - Demo Replay

> **Before you start:** [Lesson 0xF4 - API Documentation](chapter-0xF4-api-documentation.md)
>
> **Goal:** record a level while you play it, and watch it again, step by step and exactly. The file is small, because it holds only what you pressed and not what you saw. A demo that is damaged, or that belongs to another map or another version of the game, is refused.
>
> **Files:** [`lessons/0xF5-demo-replay/`](../lessons/0xF5-demo-replay/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses. `F3` shows and hides the measurements. While a demo runs, `Escape` stops it.

## What you need

- Lesson `0xF4` finished
- The idea of the fixed step from `0xC1`: the game moves in steps of 1/60 second

## New words

| Word | Meaning |
| --- | --- |
| demo | a recorded game that the program plays again |
| replay | to play a recording |
| deterministic | the same start and the same input always give the same result |
| command | what the player wants in one step: walk, turn, fire |
| delta | the difference to the value before |
| checksum | a number made from all bytes; when a byte changes, it changes |
| to diverge | to drift apart, slowly at first and then completely |

## Record the fingers, not the picture

One picture of our game has 1,280 by 720 points. Sixty of them in a second are far too much for a small file. But we do not need the pictures. Remember how the game works since `0xC1`:

```text
state of the level + command of the player  ->  next state
```

`sim_tick` looks at nothing else. It asks no clock, no window and no `rand()`. Even chance is a part of the state: a number that `rng.c` changes in a fixed way. So if we begin with the same level and give the same commands in the same order, *everything* happens again. Each shot, each growl, each lucky dodge.

A demo is therefore a list of commands. There are 60 for each second.

## Make it small

A command has four numbers with 4 bytes each (forward, sideways, turn, tilt) and the buttons. That is 16 + 2 = 18 bytes, and 1,080 bytes in a second.

But people do not change everything 60 times in a second. Whoever walks straight ahead sends the same numbers again and again. So we store what has *changed* since the step before, the delta. Two bytes tell which numbers follow:

| Bits | Meaning |
| --- | --- |
| 0 to 3 | forward, sideways, turn, tilt: does a new number follow? |
| 4 and 5 | fire and use |
| 6 and up | the weapon that was chosen |

A step in which nothing changes needs 2 bytes, and one in which everything changes needs 18. The first level of the bot has 1,728 steps. With 18 bytes each it would be 31,104 bytes. The file has 19,351, with everything else that belongs to it. The bot turns in almost every step. A person with a keyboard does better.

"Changed" means that the *bits* are different, not the value. There are two zeros, 0 and -0, and C says that they are equal. In a calculation they can still lead to different results, so we compare with `memcmp`.

## What the demo has to know

The commands fit only to the level they were made for. One step to the left in another map leads into a wall. So the demo begins with a head:

- version of the game, because another version may shoot faster
- campaign, level and difficulty
- checksum of the map file. A mod that moves one door changes it
- health, weapons and ammunition you brought from the level before
- number of steps, and a checksum of the whole level at the end

The last one is the proof. After the replay the game calculates that checksum again. If one enemy stands one millimeter beside its place, the numbers differ, and the game says "It ended differently!".

## A file like any other

A demo can come from a friend or from the internet, so it is untrusted input. The whole file has a checksum that finds accidents. But somebody can calculate a new checksum. So all commands are looked at before the first step: you cannot walk faster than a key allows, there is no weapon number 9, and the number of steps must fit exactly to the number of bytes.

## The code

```text
src/
  demo.h, demo.c               <- new: a demo in memory
  demofile.c                   <- new: a demo as a file
  sane.h, sane.c               <- new: can this player, this command exist?
  tape.h, tape.c               <- new: records and watches
  campaign.h, campaign.c       <- changed: the main campaign by name
  flow.h, flow.c               <- changed: name and checksum of the map
  game.c                       <- changed: records every level, plays demos
  packs.h, packs.c             <- changed: finds the campaign of a demo
  savegame.h, savegame.c       <- changed: checksum of a whole level
  shell.h, shell.c             <- changed: "Watch demo" in the title menu
tests/
  demo_test.c                  <- new: exact, refused, or different
tools/
  botdemo.c                    <- new: the bot records a demo
Makefile                       <- changed: the number of the lesson
changes.txt                    <- changed: one more line
```

These files in `src/` did not change. Each one was explained in the lesson on the right:

| Files in `src/` | What they do | Lesson |
| --- | --- | --- |
| `json.h`, `json.c` | turns JSON text into values | `0x62` |
| `textfile.h`, `textfile.c` | reads a whole text file | `0x62` |
| `tiledmap.h`, `tiledmap.c` | reads a Tiled map | `0x62`, `0xF1` |
| `sectors.h`, `sectors.c` | floor and ceiling heights per cell | `0x62` |
| `path.h`, `path.c` | shortest ways on a grid | `0x36` |
| `rng.h`, `rng.c` | random numbers from a seed | `0x0E` |
| `health.h`, `health.c` | health, armor and damage | `0x8A` |
| `ticker.h`, `ticker.c` | fixed steps from frame times | `0x0B` |
| `defs.h`, `defs.c` | tables of weapons, enemies and items | `0xC0` |
| `level.h`, `level.c` | a map in play: heights, collisions, sight | `0xC0`, `0xF2` |
| `sim.h`, `sim.c` | the whole state of a level and its step | `0xC1`, complete in `0xC6`, `0xF2` |
| `player.h`, `player.c` | walking, looking, falling | `0xC1` |
| `mover.h`, `mover.c` | doors and lifts | `0xC1` |
| `lines.h`, `lines.c` | what happens when a line is used or crossed | `0xC1`, `0xF2` |
| `world.h`, `world.c` | draws walls, floors and ceilings | `0xC1`, `0xF2`, `0xF0` |
| `item.h`, `item.c` | picking things up | `0xC2` |
| `sprites.h`, `sprites.c` | draws enemies and items | `0xC2`, `0xF0` |
| `arms.h`, `arms.c` | weapons and ammunition | `0xC3` |
| `shot.h`, `shot.c` | bullets, rockets, fireballs | `0xC3` |
| `hud.h`, `hud.c` | status bar and weapon picture | `0xC3`, `0xF0` |
| `view.h`, `view.c` | camera and the order of drawing | `0xC3` |
| `enemy.h`, `enemy.c` | what enemies do | `0xC4` |
| `audio.h`, `audio.c` | plays the sounds | `0xC5`, `0xF0` |
| `bot.h`, `bot.c` | a program that plays | `0xC5`, `0xF2` |
| `intro.h`, `intro.c` | the typed story | `0xC8` |
| `menu.h`, `menu.c` | moving through and drawing menus | `0xC8`, `0xC9` |
| `settings.h`, `settings.c` | the options and their file | `0xCA` |
| `binds.h`, `binds.c` | the keys and their file | `0xCB` |
| `codec.h`, `codec.c` | numbers to bytes and back, checksum | `0xCC` |
| `ending.h`, `ending.c` | results of a level and of the run | `0xCD` |
| `main.c` | hands the command line to `game_run` | `0xC0`, `0xEA` |
| `game.h` | names `game_run` | `0xC0`, `0xEA`, `0xF0`, `0xF1` |
| `polish.h`, `polish.c` | shaking, flashes, sparks and footsteps | `0xDA` |
| `polish_draw.h`, `polish_draw.c` | draws and plays them | `0xDA`, `0xF0` |
| `notes.h`, `notes.c` | turns the changes into release notes | `0xDD` |
| `version.h` | the one version number | `0xDE`, `0xF0` |
| `credits.h`, `credits.c` | names after the ending | `0xDF` |
| `stopwatch.h`, `stopwatch.c` | milliseconds on a steady clock | `0xE0` |
| `frametime.h`, `frametime.c` | average, slow and worst time | `0xE0` |
| `panel.h`, `panel.c` | lines of text over the picture | `0xE0` |
| `meter.h`, `meter.c` | measures the running game, `F3` | `0xE0`, grows until `0xE6` |
| `memuse.h`, `memuse.c` | most memory in use | `0xE1` |
| `laps.h`, `laps.c` | times of one job after the other | `0xE2` |
| `budget.h`, `budget.c` | the parts of a frame | `0xE3` |
| `prof.h`, `prof.c` | named zones that measure | `0xE4` |
| `shape.h`, `shape.c` | the level as triangles | `0xE5` |
| `goals.h`, `goals.c` | the limits the game keeps | `0xE6` |
| `review.h`, `review.c` | compares two measurements | `0xE7` |
| `manifest.h`, `manifest.c` | the list of all files | `0xE8` |
| `plist.h`, `plist.c` | turns name, version and icon into an `Info.plist` | `0xEA` |
| `appicon.h`, `appicon.c` | icon in the Dock or the taskbar | `0xEB` |
| `icns.h`, `icns.c` | lists the pictures in an icon file | `0xEB` |
| `paths.h`, `paths.c` | finds the assets and the user folder | `0xEC`, `0xF2`, `0xF4` |
| `libs.h`, `libs.c` | finds libraries other computers lack | `0xED` |
| `parcel.h`, `parcel.c` | name and checksum of a release | `0xEE` |
| `selfcheck.h`, `selfcheck.c` | checks the files, and lets the bot play | `0xEA`, `0xEF`, `0xF1` |
| `safepath.h`, `safepath.c` | finds files inside a folder and refuses every way out | `0xF0` |
| `modcheck.h`, `modcheck.c` | checks a picture, sound or map of a mod | `0xF0`, `0xF1` |
| `mods.h`, `mods.c` | lists the mods and chooses between their files and ours | `0xF0` |
| `reach.h`, `reach.c` | looks for a way from the start to an exit | `0xF1`, `0xF2` |
| `mapcheck.h`, `mapcheck.c` | checks a map and explains what is wrong | `0xF1`, `0xF2` |
| `kengine.h` | names every header of the library | `0xF2` |
| `special.h` | names what a line can do | `0xF2` |
| `cave.h`, `cave.c` | a cave, its lamps, shades and rules | `0xF3` |
| `dig.h`, `dig.c` | digs caves and keeps those that can be won | `0xF3` |
| `guide.h`, `guide.c` | a program that plays the caves | `0xF3` |
| `run.h`, `run.c` | one cave after the other, points and best result | `0xF3` |
| `scene.h`, `scene.c` | draws the caves | `0xF3` |
| `lantern.h`, `lantern.c` | window, keys and command line of the second game | `0xF3` |
| `lantern_main.c` | hands the command line to `lantern_run` | `0xF3` |
| `apidoc.h`, `apidoc.c` | reads headers and writes the reference | `0xF4` |

```c
// src/demo.h
#ifndef DEMO_H
#define DEMO_H

#include "codec.h"
#include "flow.h"

// Version of the file format.
#define DEMO_FORMAT 1
// Longest names in a demo, with their ends.
#define DEMO_NAME 24
// Most steps, half an hour, and most bytes of commands.
#define DEMO_STEPS (30 * 60 * 60)
#define DEMO_BYTES (1024 * 1024)

/**
 * @brief Whether a demo can be shown
 */
typedef enum {
  DEMO_OK,      // It can.
  DEMO_MISSING, // There is no file.
  DEMO_DAMAGED, // The file is not complete, or was changed.
  DEMO_OLD,     // The file has another format.
  DEMO_GAME,    // It was recorded with another version of the game.
  DEMO_LEVEL,   // The level is not installed.
  DEMO_MAP,     // The map is not the same.
} demo_state_t;

/**
 * @brief What a level began with, and how it ended
 */
typedef struct {
  char game[DEMO_NAME];     // Version of the game, such as "1.1.0".
  char campaign[DEMO_NAME]; // Short name of the campaign, "" for the main one.
  uint32_t map;             // Checksum of the map file.
  int level;                // Level in the campaign, from 0.
  int skill;                // Difficulty.
  bool carrying;            // Whether the player brought something along.
  player_t carry;           // What sim_carry hands over.
  int steps;                // Number of commands.
  uint32_t end;             // Checksum of the simulation after the last one.
} demo_head_t;

/**
 * @brief A recorded level
 */
typedef struct {
  demo_head_t head;         // Beginning and end.
  uint8_t data[DEMO_BYTES]; // The commands.
  size_t size;              // Bytes of data in use.
  size_t pos;               // Next byte.
  int step;                 // Next step.
  cmd_t last;               // Command of the step before.
} demo_t;

/**
 * @brief Begin to record a level
 *
 * @param d demo, more than a megabyte, so never a local variable
 * @param f run at the beginning of the level
 * @return none
 */
void demo_start(demo_t *d, const flow_t *f);

/**
 * @brief Record the command of one step
 *
 * @param d demo
 * @param c command that sim_tick receives
 * @return false when the demo is full
 */
bool demo_add(demo_t *d, const cmd_t *c);

/**
 * @brief Write a demo
 *
 * @param d demo
 * @param s simulation after the last step
 * @param path file
 * @return true on success
 */
bool demo_save(demo_t *d, const sim_t *s, const char *path);

/**
 * @brief Read a demo and check every command in it
 *
 * @param d demo, not to be used unless the result is DEMO_OK
 * @param path file
 * @return DEMO_OK, or why it cannot be used
 */
demo_state_t demo_load(demo_t *d, const char *path);

/**
 * @brief Choose the campaign of a demo and load its level
 *
 * @param d demo, set to its first step
 * @param f run, replaced
 * @param s simulation, replaced
 * @return DEMO_OK, or why it cannot be shown; then the campaign stays the same
 */
demo_state_t demo_enter(demo_t *d, flow_t *f, sim_t *s);

/**
 * @brief Command of the next step
 *
 * @param d demo
 * @param c receives the command
 * @return false at the end
 */
bool demo_next(demo_t *d, cmd_t *c);

/**
 * @brief Go back to the first step
 *
 * @param d demo
 * @return none
 */
void demo_rewind(demo_t *d);

/**
 * @brief Whether the simulation ended as it did when the demo was recorded
 *
 * @param d demo after its last step
 * @param s simulation
 * @return true when both are the same to the last bit
 */
bool demo_same(const demo_t *d, const sim_t *s);

/**
 * @brief Text for the player
 *
 * @param s state
 * @return sentence
 */
const char *demo_text(demo_state_t s);

#endif // DEMO_H
```

```c
// src/demo.c
#include "demo.h"
#include "packs.h"
#include "savegame.h"
#include "version.h"
#include <stdio.h>
#include <string.h>

// Bits of a step: 0 to 3 say which numbers have changed.
#define FIRE 16
#define USE 32
#define WEAPON_SHIFT 6

// Texts by demo_state_t.
static const char *const TEXTS[] = {
    [DEMO_OK] = "The demo is good",
    [DEMO_MISSING] = "There is no demo yet",
    [DEMO_DAMAGED] = "The demo is damaged",
    [DEMO_OLD] = "The demo has another format",
    [DEMO_GAME] = "The demo is from another version of the game",
    [DEMO_LEVEL] = "The level of the demo is not installed",
    [DEMO_MAP] = "The map of the demo was changed"};

const char *demo_text(demo_state_t s) { return TEXTS[s]; }

/**
 * @brief The four numbers of a command, to go through them in a loop
 *
 * @param c command
 * @param out receives their places
 * @return none
 */
static void numbers(cmd_t *c, float *out[4]) {
  out[0] = &c->forward, out[1] = &c->strafe;
  out[2] = &c->turn, out[3] = &c->tilt;
}

/**
 * @brief Pack the buttons, and which numbers have changed, into 16 bits
 *
 * The bytes are compared, not the values: 0 and -0 are equal numbers, and yet
 * they are not the same bits.
 *
 * @param now command
 * @param last command before
 * @return bits
 */
static uint16_t to_bits(cmd_t *now, cmd_t *last) {
  float *a[4], *b[4];
  int bits = now->weapon << WEAPON_SHIFT;
  numbers(now, a), numbers(last, b);
  for (int i = 0; i < 4; ++i)
    bits |= (memcmp(a[i], b[i], sizeof(float)) != 0) << i;
  return (uint16_t)(bits | (now->fire ? FIRE : 0) | (now->use ? USE : 0));
}

/**
 * @brief A command with the buttons of 16 bits and the numbers from before
 *
 * @param bits bits of a step
 * @param last command before
 * @return command
 */
static cmd_t from_bits(uint16_t bits, const cmd_t *last) {
  cmd_t c = *last;
  c.fire = (bits & FIRE) != 0, c.use = (bits & USE) != 0;
  c.weapon = bits >> WEAPON_SHIFT;
  return c;
}

/**
 * @brief Transfer the numbers of a command that have changed
 *
 * @param c codec
 * @param now command
 * @param bits bits of the step
 * @return none
 */
static void io_numbers(codec_t *c, cmd_t *now, uint16_t bits) {
  float *a[4];
  numbers(now, a);
  for (int i = 0; i < 4; ++i)
    if (bits >> i & 1)
      codec_float(c, a[i]);
}

/**
 * @brief Transfer one command
 *
 * @param c codec
 * @param now command, stored or replaced
 * @param last command before, replaced by this one
 * @return none
 */
static void io_command(codec_t *c, cmd_t *now, cmd_t *last) {
  uint16_t bits = c->writing ? to_bits(now, last) : 0;
  codec_u16(c, &bits);
  if (!c->writing)
    *now = from_bits(bits, last);
  io_numbers(c, now, bits), *last = *now;
}

void demo_rewind(demo_t *d) { d->pos = 0, d->step = 0, d->last = (cmd_t){0}; }

/**
 * @brief Note where a level comes from
 *
 * @param h head
 * @param f run at the beginning of the level
 * @return none
 */
static void sign(demo_head_t *h, const flow_t *f) {
  snprintf(h->game, DEMO_NAME, "%s", VERSION_TEXT);
  snprintf(h->campaign, DEMO_NAME, "%s", campaign_now()->id);
  h->map = flow_map_sum(f), h->level = f->level, h->skill = f->skill;
}

void demo_start(demo_t *d, const flow_t *f) {
  memset(&d->head, 0, sizeof(d->head));
  demo_rewind(d), d->size = 0, sign(&d->head, f);
  d->head.carrying = f->carrying;
  if (f->carrying)
    d->head.carry = f->carry;
}

bool demo_add(demo_t *d, const cmd_t *c) {
  codec_t to = {d->data, DEMO_BYTES, d->pos, true, d->step < DEMO_STEPS};
  cmd_t copy = *c;
  io_command(&to, &copy, &d->last);
  d->pos = d->size = to.pos, d->step = d->head.steps = d->step + 1;
  return to.ok;
}

bool demo_next(demo_t *d, cmd_t *c) {
  codec_t from = {d->data, d->size, d->pos, false, d->step < d->head.steps};
  if (from.ok)
    io_command(&from, c, &d->last);
  d->pos = from.pos, d->step += from.ok;
  return from.ok;
}

/**
 * @brief Load the level of a demo from the campaign that is chosen now
 *
 * @param h beginning and end of the level
 * @param f run, replaced
 * @param s simulation, replaced
 * @return DEMO_OK, or why it cannot be shown
 */
static demo_state_t enter(const demo_head_t *h, flow_t *f, sim_t *s) {
  *f = (flow_t){.level = h->level, .skill = h->skill};
  f->carrying = h->carrying, f->carry = h->carry;
  if (flow_file(f) != NULL && flow_map_sum(f) != h->map)
    return DEMO_MAP;
  return flow_enter(f, s) ? DEMO_OK : DEMO_LEVEL;
}

demo_state_t demo_enter(demo_t *d, flow_t *f, sim_t *s) {
  const campaign_t *old = campaign_now(), *c = packs_campaign(d->head.campaign);
  if (strcmp(d->head.game, VERSION_TEXT) != 0)
    return DEMO_GAME;
  demo_rewind(d), campaign_use(c);
  demo_state_t state = c != NULL ? enter(&d->head, f, s) : DEMO_LEVEL;
  return campaign_use(state == DEMO_OK ? c : old), state;
}

bool demo_same(const demo_t *d, const sim_t *s) {
  return d->step == d->head.steps && d->head.end == save_sum(s);
}
```

```c
// src/demofile.c
#include "demo.h"
#include "paths.h"
#include "raylib.h"
#include "sane.h"
#include "savegame.h"
#include <stdio.h>
#include <string.h>

// First four bytes of a file, the letters K, D, E and M.
#define MAGIC 0x4D45444Bu
// Room for everything that is not a command, more than there really is.
#define EXTRA 1024

// A file while it is written or read.
static uint8_t file[DEMO_BYTES + EXTRA];

/**
 * @brief Transfer a short text
 *
 * @param c codec
 * @param text text with room for DEMO_NAME letters
 * @return none
 */
static void io_text(codec_t *c, char *text) {
  for (int i = 0; i < DEMO_NAME; ++i) {
    uint16_t letter = (unsigned char)text[i];
    codec_u16(c, &letter), text[i] = (char)letter;
  }
  c->ok = c->ok && text[DEMO_NAME - 1] == '\0';
}

/**
 * @brief Transfer what the player brought along
 *
 * @param c codec
 * @param p player
 * @return none
 */
static void io_carry(codec_t *c, player_t *p) {
  codec_float(c, &p->health.hp), codec_float(c, &p->health.armor);
  codec_float(c, &p->health.absorb), codec_int(c, &p->weapon);
  for (int i = 0; i < AMMO_COUNT; ++i)
    codec_int(c, &p->ammo[i]);
  for (int i = 0; i < WEAPON_COUNT; ++i)
    codec_bool(c, &p->owned[i]);
}

/**
 * @brief Transfer everything but the commands
 *
 * @param c codec
 * @param h beginning and end of a level
 * @return none
 */
static void io_head(codec_t *c, demo_head_t *h) {
  io_text(c, h->game), io_text(c, h->campaign);
  codec_u32(c, &h->map), codec_int(c, &h->level), codec_int(c, &h->skill);
  codec_bool(c, &h->carrying), io_carry(c, &h->carry);
  codec_int(c, &h->steps), codec_u32(c, &h->end);
}

/**
 * @brief Transfer the first six bytes
 *
 * @param c codec
 * @return DEMO_OLD for a demo in a format that this program does not know
 */
static demo_state_t io_magic(codec_t *c) {
  uint32_t magic = MAGIC;
  uint16_t format = DEMO_FORMAT;
  codec_u32(c, &magic), codec_u16(c, &format);
  if (!c->ok || magic != MAGIC)
    return DEMO_DAMAGED;
  return format == DEMO_FORMAT ? DEMO_OK : DEMO_OLD;
}

/**
 * @brief Transfer the commands, which are bytes already
 *
 * @param c codec
 * @param d demo
 * @return none
 */
static void io_data(codec_t *c, demo_t *d) {
  uint32_t size = (uint32_t)d->size;
  codec_u32(c, &size), c->ok = c->ok && size <= DEMO_BYTES;
  d->size = c->ok && size <= c->size - c->pos ? size : 0;
  uint8_t *here = file + c->pos;
  memcpy(c->writing ? here : d->data, c->writing ? d->data : here, d->size);
  c->ok = c->ok && d->size == size, c->pos += d->size;
}

/**
 * @brief Transfer a whole file without its checksum
 *
 * @param d demo
 * @param c codec
 * @return DEMO_OK, or why the file cannot be used
 */
static demo_state_t io_file(demo_t *d, codec_t *c) {
  demo_state_t state = io_magic(c);
  if (state != DEMO_OK)
    return state;
  io_head(c, &d->head), io_data(c, d);
  return c->ok && (c->writing || c->pos == c->size) ? DEMO_OK : DEMO_DAMAGED;
}

/**
 * @brief Write the buffer to a new file and put it in place of the old one
 *
 * @param path file
 * @param size bytes to write
 * @return true on success
 */
static bool store(const char *path, size_t size) {
  const char *temp = TextFormat("%s.tmp", path);
  return path[0] != '\0' && SaveFileData(temp, file, (int)size) &&
         paths_replace(temp, path);
}

bool demo_save(demo_t *d, const sim_t *s, const char *path) {
  codec_t c = {file, sizeof(file), 0, true, true};
  d->head.end = save_sum(s);
  bool ok = io_file(d, &c) == DEMO_OK;
  uint32_t sum = codec_crc(file, c.pos);
  codec_u32(&c, &sum);
  return ok && c.ok && store(path, c.pos);
}

/**
 * @brief Read a file into the buffer
 *
 * @param path file
 * @param n receives its size, 0 when it is too small or too large
 * @return false when there is no file
 */
static bool slurp(const char *path, size_t *n) {
  FILE *f = fopen(path, "rb");
  if (f == NULL)
    return false;
  *n = fread(file, 1, sizeof(file), f);
  *n = fclose(f) == 0 && *n > 4 && *n < sizeof(file) ? *n : 0;
  return true;
}

/**
 * @brief Compare the last four bytes with the checksum of all others
 *
 * @param n size of the file
 * @return true when they are the same
 */
static bool intact(size_t n) {
  uint32_t sum = 0;
  codec_t end = {file, n, n - 4, false, n > 4};
  codec_u32(&end, &sum);
  return end.ok && sum == codec_crc(file, n - 4);
}

/**
 * @brief Whether the beginning of a demo makes sense
 *
 * @param h beginning and end of a level
 * @return true when it does
 */
static bool sane_head(const demo_head_t *h) {
  return h->steps >= 0 && h->steps <= DEMO_STEPS && h->skill >= 0 &&
         h->skill <= 2 && (!h->carrying || sane_player(&h->carry));
}

/**
 * @brief Whether every command of a demo makes sense
 *
 * A checksum only tells that a file is as it was written. Anybody can write a
 * file with a good checksum, so every number is looked at once.
 *
 * @param d demo
 * @return true when there are as many commands as there should be
 */
static bool sane_commands(demo_t *d) {
  bool ok = true;
  demo_rewind(d);
  for (cmd_t c; ok && d->step < d->head.steps;)
    ok = demo_next(d, &c) && sane_command(&c);
  return ok && d->pos == d->size;
}

/**
 * @brief Read the buffer and look at every number
 *
 * @param d demo
 * @param n bytes before the checksum
 * @return DEMO_OK, or why it cannot be used
 */
static demo_state_t decode(demo_t *d, size_t n) {
  codec_t c = {file, n, 0, false, true};
  demo_state_t state = io_file(d, &c);
  if (state != DEMO_OK)
    return state;
  return sane_head(&d->head) && sane_commands(d) ? DEMO_OK : DEMO_DAMAGED;
}

demo_state_t demo_load(demo_t *d, const char *path) {
  size_t n = 0;
  if (!slurp(path, &n))
    return DEMO_MISSING;
  return intact(n) ? decode(d, n - 4) : DEMO_DAMAGED;
}
```

```c
// src/sane.h
#ifndef SANE_H
#define SANE_H

#include "sim.h"

/**
 * @brief Whether a player can exist
 *
 * @param p player from a file
 * @return false for numbers that would index outside a table
 */
bool sane_player(const player_t *p);

/**
 * @brief Whether a command can come from keys and a mouse
 *
 * @param c command from a file
 * @return false when it walks faster than a key can, or turns absurdly far
 */
bool sane_command(const cmd_t *c);

#endif // SANE_H
```

```c
// src/sane.c
#include "sane.h"
#include <math.h>

// Fastest walk. A direction of length 1 can be a little longer by rounding.
#define WALK_LIMIT 1.001f
// Farthest turn in one step in radians, more than ten times around.
#define TURN_LIMIT 100.0f

bool sane_player(const player_t *p) {
  bool ok = p->weapon >= 0 && p->weapon < WEAPON_COUNT;
  for (int i = 0; i < AMMO_COUNT; ++i)
    ok = ok && p->ammo[i] >= 0 && p->ammo[i] <= AMMO_MAX[i];
  return ok && p->health.hp >= 0.0f && p->health.hp <= HEALTH_MAX &&
         p->health.armor >= 0.0f && p->health.armor <= ARMOR_MAX;
}

bool sane_command(const cmd_t *c) {
  return fabsf(c->forward) <= WALK_LIMIT && fabsf(c->strafe) <= WALK_LIMIT &&
         fabsf(c->turn) <= TURN_LIMIT && fabsf(c->tilt) <= TURN_LIMIT &&
         c->weapon >= 0 && c->weapon <= WEAPON_COUNT;
}
```

```c
// src/tape.h
#ifndef TAPE_H
#define TAPE_H

#include "demo.h"
#include <stdio.h>

// The demo of the last level, in the user folder.
#define TAPE_FILE "last.dem"

/**
 * @brief Record the level that begins now
 *
 * @param f run
 * @return none
 */
void tape_record(const flow_t *f);

/**
 * @brief Watch a demo from its first step
 *
 * @param path file
 * @param f run, replaced on success
 * @param s simulation, replaced on success
 * @return DEMO_OK, or why it cannot be watched
 */
demo_state_t tape_watch(const char *path, flow_t *f, sim_t *s);

/**
 * @brief Neither record nor watch from now on
 *
 * After a save was loaded the beginning of the level is missing, so the rest
 * is not worth recording. The campaign from before a demo is chosen again.
 *
 * @param none
 * @return none
 */
void tape_off(void);

/**
 * @brief Whether a demo is being watched
 *
 * @param none
 * @return true until tape_off
 */
bool tape_watching(void);

/**
 * @brief Whether the demo that is being watched has no more steps
 *
 * @param none
 * @return true after the last one
 */
bool tape_over(void);

/**
 * @brief Record a command, or replace it by the one of the demo
 *
 * @param c command that sim_tick will receive
 * @return false when the demo has no more steps
 */
bool tape_step(cmd_t *c);

/**
 * @brief Store what was recorded, or compare the end of the demo; then stop
 *
 * @param s simulation at the end of the level
 * @param path file for the recording
 * @return text for the player, "" after a recording
 */
const char *tape_end(const sim_t *s, const char *path);

/**
 * @brief Play a demo without a window and print what happens
 *
 * @param path file
 * @param out receives the lines
 * @return true when it ended exactly as recorded
 */
bool tape_report(const char *path, FILE *out);

#endif // TAPE_H
```

```c
// src/tape.c
#include "tape.h"

/**
 * @brief What the tape does
 */
typedef enum {
  TAPE_OFF,    // Nothing.
  TAPE_RECORD, // It takes down every command.
  TAPE_WATCH,  // It gives the commands.
} tape_mode_t;

// The demo, and what happens to it.
static demo_t demo;
static tape_mode_t mode;
// Campaign that was chosen before a demo.
static const campaign_t *before;

void tape_record(const flow_t *f) {
  tape_off(), demo_start(&demo, f), mode = TAPE_RECORD;
}

demo_state_t tape_watch(const char *path, flow_t *f, sim_t *s) {
  tape_off(), before = campaign_now();
  demo_state_t state = demo_load(&demo, path);
  state = state == DEMO_OK ? demo_enter(&demo, f, s) : state;
  mode = state == DEMO_OK ? TAPE_WATCH : TAPE_OFF;
  return state;
}

void tape_off(void) {
  if (mode == TAPE_WATCH)
    campaign_use(before);
  mode = TAPE_OFF;
}

bool tape_watching(void) { return mode == TAPE_WATCH; }

bool tape_over(void) { return demo.step >= demo.head.steps; }

bool tape_step(cmd_t *c) {
  if (mode == TAPE_WATCH)
    return demo_next(&demo, c);
  if (mode == TAPE_RECORD && !demo_add(&demo, c))
    tape_off();
  return true;
}

/**
 * @brief How a demo that was watched has ended
 *
 * @param s simulation
 * @return text for the player
 */
static const char *verdict(const sim_t *s) {
  if (!tape_over())
    return "The demo was stopped";
  return demo_same(&demo, s) ? "The demo has ended" : "It ended differently!";
}

const char *tape_end(const sim_t *s, const char *path) {
  const char *text = mode == TAPE_WATCH ? verdict(s) : "";
  if (mode == TAPE_RECORD)
    demo_save(&demo, s, path);
  return tape_off(), text;
}

// Run and level of a demo without a window.
static flow_t flow;
static sim_t sim;

/**
 * @brief Print where a demo ended
 *
 * @param out receives the lines
 * @return true when it ended exactly as recorded
 */
static bool print_end(FILE *out) {
  bool same = demo_same(&demo, &sim);
  fprintf(out, "level %d, skill %d: %d steps, %d kills, %d health\n",
          flow.level + 1, flow.skill, sim.tick, sim.tally.kills,
          (int)sim.player.health.hp);
  return fprintf(out, "demo: %s\n", tape_end(&sim, "")), same;
}

bool tape_report(const char *path, FILE *out) {
  demo_state_t state = tape_watch(path, &flow, &sim);
  if (state != DEMO_OK)
    return fprintf(out, "demo: %s\n", demo_text(state)), false;
  for (cmd_t c; tape_step(&c);)
    sim_tick(&sim, &c);
  return print_end(out);
}
```

```c
// src/campaign.h
#ifndef CAMPAIGN_H
#define CAMPAIGN_H

// Number of levels of the main campaign.
#define CAMPAIGN_COUNT 6

/**
 * @brief One level of the campaign
 */
typedef struct {
  const char *name; // Name for the player.
  const char *file; // Tiled map.
  int par;          // Seconds a good run takes.
  const char *idea; // What the level teaches.
} stage_t;

/**
 * @brief Levels that belong together
 */
typedef struct {
  const char *id;        // Short name for files, empty for the main campaign.
  const char *name;      // Name for the player.
  const stage_t *stages; // Levels in playing order.
  int count;             // Number of levels.
} campaign_t;

/**
 * @brief The levels of the main campaign in playing order
 */
extern const stage_t CAMPAIGN[CAMPAIGN_COUNT];

/**
 * @brief The campaign that the game was made for
 *
 * @param none
 * @return campaign with an empty short name
 */
const campaign_t *campaign_main(void);

/**
 * @brief The campaign that is being played
 *
 * @param none
 * @return campaign, the main one until another one is chosen
 */
const campaign_t *campaign_now(void);

/**
 * @brief Choose the campaign to play
 *
 * @param c campaign that stays in memory, NULL for the main one
 * @return none
 */
void campaign_use(const campaign_t *c);

#endif // CAMPAIGN_H
```

```c
// src/campaign.c
#include "campaign.h"
#include <stddef.h>

const stage_t CAMPAIGN[CAMPAIGN_COUNT] = {
    {"The Gatehouse", "assets/maps/level1.json", 60, "walk, doors, a key"},
    {"The Cisterns", "assets/maps/level2.json", 105, "pits and a lift"},
    {"The Foundry", "assets/maps/level3.json", 135, "two keys, crossfire"},
    {"The Archive", "assets/maps/level4.json", 175, "shelves, a teleporter"},
    {"The Pit", "assets/maps/level5.json", 210, "three keys, big fights"},
    {"The Warden", "assets/maps/level6.json", 90, "the last guard"},
};

// The campaign that comes with the game, and the one that is played.
static const campaign_t MAIN = {"", "The Keep", CAMPAIGN, CAMPAIGN_COUNT};
static const campaign_t *now = &MAIN;

const campaign_t *campaign_main(void) { return &MAIN; }

const campaign_t *campaign_now(void) { return now; }

void campaign_use(const campaign_t *c) { now = c != NULL ? c : &MAIN; }
```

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
  int level;      // Current level, from 0, the count when finished.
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
 * @brief Map file of the current level, or the one a mod has for it
 *
 * @param f run
 * @return path, NULL when the run is over
 */
const char *flow_file(const flow_t *f);

/**
 * @brief Checksum of the map file of the current level
 *
 * @param f run
 * @return CRC-32 of all its bytes, 0 when there is none
 */
uint32_t flow_map_sum(const flow_t *f);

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
#include "codec.h"
#include "mods.h"
#include <string.h>

void flow_new(flow_t *f, int skill) {
  memset(f, 0, sizeof(*f));
  f->skill = skill;
}

const char *flow_file(const flow_t *f) {
  const campaign_t *c = campaign_now();
  bool there = f->level >= 0 && f->level < c->count;
  return there ? mods_file(c->stages[f->level].file) : NULL;
}

uint32_t flow_map_sum(const flow_t *f) {
  const char *path = flow_file(f);
  int size = 0;
  unsigned char *data = path ? LoadFileData(path, &size) : NULL;
  uint32_t sum = data ? codec_crc(data, (size_t)size) : 0;
  return UnloadFileData(data), sum;
}

bool flow_enter(const flow_t *f, sim_t *s) {
  const char *path = flow_file(f);
  if (path == NULL || !sim_load(s, path, f->skill))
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
  return ++f->level < campaign_now()->count;
}
```

```c
// src/game.c
#include "game.h"
#include "appicon.h"
#include "audio.h"
#include "binds.h"
#include "credits.h"
#include "ending.h"
#include "flow.h"
#include "hud.h"
#include "intro.h"
#include "manifest.h"
#include "menu.h"
#include "paths.h"
#include "meter.h"
#include "mods.h"
#include "packs.h"
#include "polish_draw.h"
#include "prof.h"
#include "savegame.h"
#include "selfcheck.h"
#include "settings.h"
#include "shell.h"
#include "sprites.h"
#include "tape.h"
#include "ticker.h"
#include "version.h"
#include "view.h"
#include "world.h"
#include "rlgl.h"
#include <stdio.h>
#include <string.h>

// Window size at the start.
#define WIDTH 1280
#define HEIGHT 720
// Most steps in one frame, so a long pause does not freeze the game.
#define MAX_TICKS 5
// Files in the user folder.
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
// True after a level could not be loaded.
static bool failed;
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
  settings_save(&settings, paths_user(SETTINGS_FILE));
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
 * @brief Map file of the current level
 *
 * @param none
 * @return path
 */
static const char *level_file(void) {
  const campaign_t *c = campaign_now();
  return flow.level < c->count ? c->stages[flow.level].file : "no level";
}

/**
 * @brief Load the current level of the run and play it
 *
 * A level that cannot be loaded ends the game with an error, and says why.
 *
 * @param none
 * @return none
 */
static void enter_level(void) {
  meter_load(), running = flow_enter(&flow, &sim), meter_loaded("level");
  tape_record(&flow), resume();
  if (!running)
    failed = true, fprintf(stderr, "cannot load: %s\n", level_file());
}

/**
 * @brief Load or save the slot of a row
 *
 * @param command CMD_LOAD or CMD_SAVE
 * @param path file of the slot
 * @return none
 */
static void use_slot(command_t command, const char *path) {
  if (command == CMD_SAVE)
    note = save_write(path, &flow, &sim) ? "Saved" : "Not saved!";
  else if (save_read(path, &flow, &sim))
    tape_off(), resume();
  else
    note = "This slot is empty or damaged";
}

/**
 * @brief Choose the campaign of a row, and say why when it cannot be played
 *
 * @param row row, 0 for the main campaign
 * @return none
 */
static void choose_pack(int row) {
  const pack_t *p = packs_get(row - 1);
  bool ok = row == 0 || (p != NULL && p->why[0] == '\0');
  if (ok)
    campaign_use(row == 0 ? NULL : &p->campaign);
  note = ok ? "Chosen. Now start a new game." : p != NULL ? p->why : "No pack";
}

/**
 * @brief Watch the demo of the last level, or say why that is not possible
 *
 * @param none
 * @return none
 */
static void watch(void) {
  demo_state_t state = tape_watch(paths_user(TAPE_FILE), &flow, &sim);
  if (state == DEMO_OK)
    resume();
  else
    note = demo_text(state);
}

/**
 * @brief Start, load or save a level when a menu row asks for it
 *
 * The story belongs to the main campaign, so a pack begins with its level.
 *
 * @param command command
 * @param row row it belongs to
 * @return none
 */
static void execute_level(command_t command, int row) {
  bool pack = campaign_now()->id[0] != '\0';
  if (command == CMD_RETRY || (command == CMD_NEW && pack))
    enter_level();
  if (command == CMD_LOAD || command == CMD_SAVE)
    use_slot(command, paths_user(save_path(row)));
}

/**
 * @brief Choose a pack or watch a demo when a menu row asks for it
 *
 * @param command command
 * @param row row it belongs to
 * @return none
 */
static void execute_extra(command_t command, int row) {
  if (command == CMD_PACK)
    choose_pack(row);
  if (command == CMD_DEMO)
    watch();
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
 * @brief Give the picked action a key and store all keys
 *
 * @param key raylib key
 * @return none
 */
static void take_key(int key) {
  binds_set(&binds, (action_t)shell.pick, key);
  binds_save(&binds, paths_user(KEYS_FILE));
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
    take_key(key);
  waiting = false;
}

/**
 * @brief Do what a menu row asks for
 *
 * @param c command
 * @param row row it belongs to
 * @param step direction of a change
 * @return none
 */
static void obey(command_t c, int row, int step) {
  execute(c, row, step), execute_level(c, row), execute_extra(c, row);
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
  obey(command, row, p.step);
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
 * @brief Tell the effects and the sounds about the step
 *
 * @param chance chance before the step
 * @return none
 */
static void show_step(rng_t chance) {
  polish_step(&polish, &sim, chance);
  audio_events(sim.events, sim.player.weapon), polish_sound(&polish);
}

/**
 * @brief Run one simulation step, unless a demo has no more of them
 *
 * @param none
 * @return none
 */
static void step(void) {
  rng_t chance = sim.rng;
  if (!tape_step(&pending))
    return;
  last_eye = sim_eye(&sim), sim_tick(&sim, &pending), show_step(chance);
  pending.turn = pending.tilt = 0.0f;
  pending.use = false, pending.weapon = 0;
}

/**
 * @brief Leave the level when it is won or lost, and keep its demo
 *
 * @param none
 * @return none
 */
static void check_end(void) {
  if (sim.status != SIM_PLAYING)
    tape_end(&sim, paths_user(TAPE_FILE));
  if (sim.status == SIM_DEAD)
    shell_go(&shell, SCR_DEAD);
  if (sim.status == SIM_DONE)
    shell_go(&shell, flow_finish(&flow, &sim) ? SCR_TALLY : SCR_ENDING);
}

/**
 * @brief Go back to the title when a demo is over, or when it is stopped
 *
 * @param stop true on the frame Escape went down
 * @return none
 */
static void check_demo(bool stop) {
  if (!tape_over() && !stop)
    return;
  const char *text = tape_end(&sim, "");
  shell_go(&shell, SCR_TITLE), note = text;
}

/**
 * @brief Run the steps that belong to this frame
 *
 * @param none
 * @return none
 */
static void run_steps(void) {
  collect_input();
  for (int n = ticker_update(&ticker, GetFrameTime(), MAX_TICKS); n > 0; --n)
    step();
}

/**
 * @brief Look for the end of a level that is being played, or for a pause
 *
 * @param stop true on the frame Escape went down
 * @return none
 */
static void check_play(bool stop) {
  if (stop || !IsWindowFocused())
    shell_go(&shell, SCR_PAUSE);
  check_end();
}

/**
 * @brief Update the running game, or the demo
 *
 * @param none
 * @return none
 */
static void update_play(void) {
  bool stop = IsKeyPressed(KEY_ESCAPE);
  run_steps();
  tape_watching() ? check_demo(stop) : check_play(stop);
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
 * @brief Name of the pack in a row
 *
 * @param row row, 0 for the main campaign
 * @return name, or a word when there is no pack to play
 */
static const char *pack_value(int row) {
  const pack_t *p = packs_get(row - 1);
  if (p == NULL)
    return row == 0 ? "The Keep" : "-";
  return p->why[0] == '\0' ? p->name : "damaged";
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
  return shell.screen == SCR_PACKS ? pack_value(row) : "";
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
  const stage_t *stages = campaign_now()->stages;
  ending_draw(stages[flow.level - 1].name, &sim.tally, sim.tick);
  menu_note(0.8f, TextFormat("Next: %s", stages[flow.level].name));
}

/**
 * @brief Draw the results of the whole run
 *
 * @param none
 * @return none
 */
static void draw_ending(void) {
  const campaign_t *c = campaign_now();
  ending_draw(c->id[0] == '\0' ? "The keep is dark again" : c->name,
              &flow.total, flow.ticks);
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
  if (tape_watching())
    menu_note(0.12f, "Demo. ESC stops it.");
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
  settings_reset(&settings),
      settings_load(&settings, paths_user(SETTINGS_FILE));
  binds_reset(&binds), binds_load(&binds, paths_user(KEYS_FILE));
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
  appicon_set(mods_file("assets/icon.png"));
  meter_loaded("window");
}

/**
 * @brief Load every picture, those of the mods first
 *
 * @param none
 * @return true when every file was found
 */
static bool load_pictures(void) {
  bool ok = world_load(mods_file("assets/tiles.png"));
  ok = sprites_load() && ok, ok = hud_load() && ok;
  return meter_loaded("pictures"), ok;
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
  ok = load_pictures() && ok, load_options();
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

/**
 * @brief Show one picture after the other until the player leaves
 *
 * @param none
 * @return none
 */
static void loop(void) {
  shell_go(&shell, SCR_TITLE);
  note = mods_count() > 0 ? "Playing with mods" : "";
  while (running && !WindowShouldClose())
    measure(), update(), draw();
}

/**
 * @brief Open the window and play until the player quits
 *
 * @param none
 * @return 0 on success, 1 when a file is missing
 */
static int play(void) {
  bool ok = running = start();
  loop();
  return stop(), ok && !failed ? 0 : 1;
}

/**
 * @brief Whether the first word of the command line is a certain one
 *
 * @param argc number of words
 * @param argv words
 * @param word word to look for
 * @return true when it is there
 */
static bool asked(int argc, char **argv, const char *word) {
  return argc > 1 && strcmp(argv[1], word) == 0;
}

/**
 * @brief Find the mods and the packs
 *
 * @param mods false plays without mods
 * @return none
 */
static void open_extras(bool mods) {
  if (mods)
    mods_open(paths_user(MODS_FOLDER), stderr);
  packs_open(PACKS_SHIPPED, paths_user(PACKS_FOLDER));
}

/**
 * @brief Play a demo without a window
 *
 * @param path file, NULL for the one in the user folder
 * @return exit code, 0 when it ended as recorded
 */
static int play_demo(const char *path) {
  return tape_report(path ? path : paths_user(TAPE_FILE), stdout) ? 0 : 1;
}

/**
 * @brief List packs or mods, or play a demo, when the command line asks for it
 *
 * @param argc number of words
 * @param argv words
 * @return exit code, -1 when it does not
 */
static int list_extras(int argc, char **argv) {
  if (asked(argc, argv, "--packs"))
    return packs_report(stdout) == 0 ? 0 : 1;
  if (asked(argc, argv, "--demo"))
    return play_demo(argc > 2 ? argv[2] : NULL);
  return asked(argc, argv, "--mods") ? mods_report(stdout), 0 : -1;
}

/**
 * @brief Do something without a window when the command line asks for it
 *
 * The files of the game are checked before anything in the user folder is
 * touched, so a broken game leaves no folder behind.
 *
 * @param argc number of words
 * @param argv words
 * @return exit code, -1 when the game should be played
 */
static int run_tool(int argc, char **argv) {
  if (asked(argc, argv, "--check"))
    return selfcheck_run();
  if (!manifest_ready(".", stderr))
    return 1;
  open_extras(!asked(argc, argv, "--no-mods"));
  return list_extras(argc, argv);
}

int game_run(int argc, char **argv) {
  SetTraceLogLevel(LOG_NONE);
  paths_app("kENGINE", "assets/tiles.png"), paths_start();
  int code = run_tool(argc, argv);
  SetTraceLogLevel(LOG_INFO);
  return code >= 0 ? code : play();
}
```

```c
// src/packs.h
#ifndef PACKS_H
#define PACKS_H

#include "campaign.h"
#include "mapcheck.h"
#include "safepath.h"
#include <stdio.h>

// Folder of the packs inside the user folder, and those of the game.
#define PACKS_FOLDER "packs"
#define PACKS_SHIPPED "assets/packs"
// The list inside a pack.
#define PACK_FILE "pack.cfg"
// Most packs, and most levels in one of them.
#define PACKS_MAX 5
#define PACK_LEVELS 8
// Longest folder name and longest title, with their ends.
#define PACK_ID 24
#define PACK_TITLE 32

/**
 * @brief One map pack
 */
typedef struct {
  char id[PACK_ID];                     // Name of the folder.
  char name[PACK_TITLE];                // Name for the player.
  char titles[PACK_LEVELS][PACK_TITLE]; // Names of the levels.
  char folder[SAFE_PATH];               // Full name of the folder.
  char files[PACK_LEVELS][SAFE_PATH];   // Full names of the maps.
  stage_t stages[PACK_LEVELS];          // The levels for the campaign.
  campaign_t campaign;                  // What campaign_use receives.
  char why[MAPCHECK_TEXT * 2];          // First problem, empty when it is fine.
} pack_t;

/**
 * @brief Read the list of a pack and check every map in it
 *
 * @param p pack, filled in, must stay where it is as long as it is played
 * @param home folder that holds the folder of the pack
 * @param id name of the folder
 * @return true when the pack can be played, otherwise p->why says why not
 */
bool pack_load(pack_t *p, const char *home, const char *id);

/**
 * @brief Find the packs of the game, then those of the player
 *
 * @param shipped folder with the packs of the game
 * @param user folder with the packs of the player, need not exist
 * @return number of packs, the damaged ones included
 */
int packs_open(const char *shipped, const char *user);

/**
 * @brief One pack
 *
 * @param i number from 0
 * @return pack, NULL when there is none
 */
const pack_t *packs_get(int i);

/**
 * @brief Campaign with a certain short name
 *
 * @param id name of a folder, "" for the main campaign
 * @return campaign, NULL when there is no such pack or it cannot be played
 */
const campaign_t *packs_campaign(const char *id);

/**
 * @brief Print every pack with its levels or its problem
 *
 * @param out receives the lines
 * @return number of packs that cannot be played
 */
int packs_report(FILE *out);

#endif // PACKS_H
```

```c
// src/packs.c
#include "packs.h"
#include "raylib.h"
#include "textfile.h"
#include <ctype.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

// Largest list in bytes, and most lines in it.
#define LIST_MAX 2048
#define LINES_MAX 64
// First line of every list. The number changes when the format changes.
#define MAGIC "kengine-pack 1"
// Longest time a level may ask for, in seconds.
#define PAR_MAX 3600

// All packs.
static pack_t packs[PACKS_MAX];
static int count;
// Text of the list that is being read, with room for one byte too many.
static char text[LIST_MAX + 2];
static char *lines[LINES_MAX];

/**
 * @brief Write down a problem
 *
 * @param p pack
 * @param format text as for printf
 * @param ... values
 * @return false, so that a check can end with it
 */
static bool fail(pack_t *p, const char *format, ...) {
  va_list args;
  va_start(args, format);
  vsnprintf(p->why, sizeof(p->why), format, args);
  va_end(args);
  return false;
}

/**
 * @brief Whether a folder name can be part of the name of a save file
 *
 * Only small letters, because some disks do not tell "Annex" from "annex".
 *
 * @param id name of the folder
 * @return true for small letters, digits, '-' and '_'
 */
static bool good_id(const char *id) {
  size_t n = strspn(id, "abcdefghijklmnopqrstuvwxyz0123456789-_");
  return n > 0 && n < PACK_ID && id[n] == '\0';
}

/**
 * @brief Copy a title when it is short and has only letters we can draw
 *
 * @param to receives the title, PACK_TITLE bytes
 * @param from text from the list
 * @return true when it was copied
 */
static bool copy_title(char *to, const char *from) {
  size_t n = strlen(from);
  bool ok = n > 0 && n < PACK_TITLE;
  for (size_t i = 0; ok && i < n; ++i)
    ok = isprint((unsigned char)from[i]);
  return ok && strcpy(to, from) == to;
}

/**
 * @brief Find a map inside a pack
 *
 * @param folder folder of the pack
 * @param file name of the map
 * @param out receives the full name, SAFE_PATH bytes
 * @return NULL, or what is wrong
 */
static const char *find_map(const char *folder, const char *file, char *out) {
  safe_t s = safepath_file(folder, file, out);
  return s == SAFE_OK ? NULL : TextFormat("level %s", safepath_text(s));
}

/**
 * @brief Store the next level after its line was taken apart
 *
 * @param p pack
 * @param file name of the map inside the pack
 * @param par seconds a good run takes
 * @param title name of the level
 * @return NULL, or what is wrong
 */
static const char *add_level(pack_t *p, const char *file, int par,
                             const char *title) {
  int i = p->campaign.count++;
  p->stages[i] = (stage_t){p->titles[i], p->files[i], par, ""};
  if (par < 1 || par > PAR_MAX || !copy_title(p->titles[i], title))
    return "level has a bad time or title";
  return find_map(p->folder, file, p->files[i]);
}

/**
 * @brief Read "file seconds title"
 *
 * @param p pack
 * @param rest text after the word level
 * @return NULL, or what is wrong
 */
static const char *read_level(pack_t *p, const char *rest) {
  char file[SAFE_NAME];
  int par = 0, at = 0, n = sscanf(rest, "%95s %5d %n", file, &par, &at);
  if (n != 2 || at == 0)
    return "write: level, file, seconds, title";
  return p->campaign.count < PACK_LEVELS ? add_level(p, file, par, rest + at)
                                         : "more than 8 levels";
}

/**
 * @brief Read one line after the first
 *
 * @param p pack
 * @param line line without spaces at its ends
 * @return NULL, or what is wrong
 */
static const char *read_line(pack_t *p, const char *line) {
  if (strncmp(line, "level ", 6) == 0)
    return read_level(p, line + 6);
  if (strncmp(line, "name ", 5) == 0)
    return copy_title(p->name, line + 5) ? NULL : "bad name";
  return line[0] == '\0' || line[0] == '#' ? NULL : "unknown word";
}

/**
 * @brief Read every line of the list
 *
 * @param p pack
 * @return true when all are fine
 */
static bool read_lines(pack_t *p) {
  int n = text_lines(text, lines, LINES_MAX), i = 1;
  bool ok = n > 0 && strcmp(lines[0], MAGIC) == 0;
  const char *why = ok ? NULL : "must be " MAGIC;
  while (why == NULL && i < n)
    why = read_line(p, lines[i++]);
  return why == NULL || fail(p, "line %d: %s", i, why);
}

/**
 * @brief Read a file that must be a text of at most LIST_MAX bytes
 *
 * @param path full name
 * @return false when it is larger, cannot be read or has a zero byte in it
 */
static bool slurp(const char *path) {
  int n = file_read(path, text, sizeof(text));
  return n >= 0 && n <= LIST_MAX && (int)strlen(text) == n;
}

/**
 * @brief Read the list of a pack into the memory
 *
 * @param p pack with its folder
 * @return true when it is a text that is not too large
 */
static bool read_text(pack_t *p) {
  char path[SAFE_PATH];
  safe_t s = safepath_file(p->folder, PACK_FILE, path);
  if (s != SAFE_OK)
    return fail(p, PACK_FILE " %s", safepath_text(s));
  return slurp(path) || fail(p, PACK_FILE " is too large or is no text");
}

/**
 * @brief The list named the pack and at least one level
 *
 * @param p pack
 * @return true when all is well
 */
static bool check_complete(pack_t *p) {
  if (p->name[0] == '\0')
    return fail(p, PACK_FILE " has no line with the name");
  return p->campaign.count > 0 || fail(p, PACK_FILE " has no level");
}

/**
 * @brief Check every map of a pack
 *
 * @param p pack
 * @return true when all can be played
 */
static bool check_maps(pack_t *p) {
  char why[MAPCHECK_TEXT];
  for (int i = 0; i < p->campaign.count; ++i)
    if (!mapcheck_file(p->files[i], why))
      return fail(p, "%s: %s", GetFileName(p->files[i]), why);
  return true;
}

/**
 * @brief Find the folder of a pack
 *
 * @param p pack
 * @param home folder that holds the folder of the pack
 * @param id name of the folder
 * @return true when it is a real folder with a good name
 */
static bool find_folder(pack_t *p, const char *home, const char *id) {
  snprintf(p->id, sizeof(p->id), "%s", id);
  if (!good_id(id))
    return fail(p, "the folder needs a short name in small letters");
  safe_t s = safepath_folder(home, id, p->folder);
  return s == SAFE_OK || fail(p, "the folder %s", safepath_text(s));
}

bool pack_load(pack_t *p, const char *home, const char *id) {
  memset(p, 0, sizeof(*p));
  bool ok = find_folder(p, home, id) && read_text(p) && read_lines(p) &&
            check_complete(p) && check_maps(p);
  p->campaign = (campaign_t){p->id, p->name, p->stages, p->campaign.count};
  return ok;
}

/**
 * @brief Whether an earlier pack has the same name
 *
 * @param id name of the folder
 * @return true when one has
 */
static bool taken(const char *id) {
  for (int i = 0; i < count; ++i)
    if (strcmp(packs[i].id, id) == 0)
      return true;
  return false;
}

/**
 * @brief Add one pack, damaged or not
 *
 * @param home folder that holds the folder of the pack
 * @param id name of the folder
 * @return none
 */
static void add(const char *home, const char *id) {
  if (id[0] == '.' || count == PACKS_MAX)
    return;
  if (pack_load(&packs[count], home, id) && taken(id))
    fail(&packs[count], "another pack has the same name");
  ++count;
}

/**
 * @brief Order for qsort: by the alphabet
 *
 * @param a first path
 * @param b second path
 * @return negative when a comes first
 */
static int by_name(const void *a, const void *b) {
  return strcmp(*(char *const *)a, *(char *const *)b);
}

/**
 * @brief Add every pack in a folder
 *
 * @param home folder that exists
 * @return none
 */
static void add_all(const char *home) {
  FilePathList l = LoadDirectoryFiles(home);
  qsort(l.paths, l.count, sizeof(l.paths[0]), by_name);
  for (unsigned i = 0; i < l.count; ++i)
    add(home, GetFileName(l.paths[i]));
  UnloadDirectoryFiles(l);
}

int packs_open(const char *shipped, const char *user) {
  campaign_use(NULL), count = 0;
  if (DirectoryExists(shipped))
    add_all(shipped);
  if (DirectoryExists(user))
    add_all(user);
  return count;
}

const pack_t *packs_get(int i) {
  return i >= 0 && i < count ? &packs[i] : NULL;
}

const campaign_t *packs_campaign(const char *id) {
  if (id[0] == '\0')
    return campaign_main();
  for (int i = 0; i < count; ++i)
    if (strcmp(packs[i].id, id) == 0 && packs[i].why[0] == '\0')
      return &packs[i].campaign;
  return NULL;
}

/**
 * @brief Print one pack
 *
 * @param p pack
 * @param out receives the lines
 * @return 1 when it cannot be played, 0 otherwise
 */
static int print_pack(const pack_t *p, FILE *out) {
  bool bad = p->why[0] != '\0';
  fprintf(out, "pack %s: %s\n", p->id, bad ? p->why : p->name);
  for (int i = 0; !bad && i < p->campaign.count; ++i)
    fprintf(out, "  %d. %s, %d s\n", i + 1, p->titles[i], p->stages[i].par);
  return bad;
}

int packs_report(FILE *out) {
  int bad = 0;
  for (int i = 0; i < count; ++i)
    bad += print_pack(&packs[i], out);
  return fprintf(out, "packs: %d, cannot be played: %d\n", count, bad), bad;
}
```

```c
// src/savegame.h
#ifndef SAVEGAME_H
#define SAVEGAME_H

#include "flow.h"
#include "version.h"

// Version of the file format: the major version of the game.
#define SAVE_VERSION VERSION_MAJOR
// Number of slots.
#define SAVE_SLOTS 3
// Largest file in bytes.
#define SAVE_MAX 65536

/**
 * @brief Write the whole game, keeping the old file if anything fails
 *
 * @param path file
 * @param f run
 * @param s simulation
 * @return true on success
 */
bool save_write(const char *path, const flow_t *f, const sim_t *s);

/**
 * @brief Read a game
 *
 * The level comes from its map file. Everything that moves comes from the
 * save. A missing, damaged or impossible file changes nothing.
 *
 * @param path file
 * @param f run, untouched on failure
 * @param s simulation, untouched on failure
 * @return true on success
 */
bool save_read(const char *path, flow_t *f, sim_t *s);

/**
 * @brief Checksum of everything about a level that a save would hold
 *
 * @param s simulation
 * @return equal numbers for simulations that go on in the same way
 */
uint32_t save_sum(const sim_t *s);

/**
 * @brief File name of a slot of the campaign that is being played
 *
 * Every map pack has files of its own, such as "annex-slot1.sav".
 *
 * @param slot 0 to SAVE_SLOTS - 1
 * @return path, valid until the next call
 */
const char *save_path(int slot);

#endif // SAVEGAME_H
```

```c
// src/savegame.c
#include "savegame.h"
#include "codec.h"
#include "paths.h"
#include "sane.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Number of chunks in a file.
#define CHUNKS 5
// Fastest believable projectile in units per second.
#define SPEED_MAX 100.0f

/**
 * @brief Everything one file describes
 */
typedef struct {
  flow_t flow; // Run.
  sim_t sim;   // Level in play.
} game_t;

// Function that transfers the content of one chunk.
typedef void (*chunk_fn)(codec_t *c, game_t *g);

// Game while it is written or read.
static game_t work;
// File content.
static uint8_t bytes[SAVE_MAX];

/**
 * @brief Transfer weapons, ammunition and keys
 *
 * @param c codec
 * @param p player
 * @return none
 */
static void io_belongings(codec_t *c, player_t *p) {
  codec_int(c, &p->weapon);
  for (int i = 0; i < WEAPON_COUNT; ++i)
    codec_bool(c, &p->owned[i]);
  for (int i = 0; i < 3; ++i)
    codec_int(c, &p->ammo[i]), codec_bool(c, &p->keys[i]);
}

/**
 * @brief Transfer a player
 *
 * @param c codec
 * @param p player
 * @return none
 */
static void io_player(codec_t *c, player_t *p) {
  codec_float(c, &p->pos.x), codec_float(c, &p->pos.y), codec_float(c, &p->z);
  codec_float(c, &p->vz), codec_float(c, &p->yaw), codec_float(c, &p->pitch);
  codec_float(c, &p->health.hp), codec_float(c, &p->health.armor);
  codec_float(c, &p->health.absorb), codec_float(c, &p->cooldown);
  io_belongings(c, p);
}

/**
 * @brief Transfer counters
 *
 * @param c codec
 * @param t counters
 * @return none
 */
static void io_tally(codec_t *c, tally_t *t) {
  codec_int(c, &t->kills), codec_int(c, &t->enemies);
  codec_int(c, &t->items), codec_int(c, &t->item_total);
  codec_int(c, &t->secrets), codec_int(c, &t->secret_total);
  codec_int(c, &t->score);
}

/**
 * @brief PLYR: the player now and the player carried into the level
 *
 * @param c codec
 * @param g game
 * @return none
 */
static void io_plyr(codec_t *c, game_t *g) {
  io_player(c, &g->sim.player);
  codec_bool(c, &g->flow.carrying);
  io_player(c, &g->flow.carry);
}

/**
 * @brief Transfer the walking field, so enemies keep their way
 *
 * Steps are stored plus one, which turns "no way" from -1 into 0.
 *
 * @param c codec
 * @param f field
 * @return none
 */
static void io_nav(codec_t *c, field_t *f) {
  for (int i = 0; i < PATH_MAX; ++i) {
    uint16_t steps = (uint16_t)(f->dist[i] + 1);
    codec_u16(c, &steps);
    f->dist[i] = (int)steps - 1;
  }
}

/**
 * @brief WRLD: level, difficulty, time, chance and found secrets
 *
 * @param c codec
 * @param g game
 * @return none
 */
static void io_wrld(codec_t *c, game_t *g) {
  codec_int(c, &g->flow.level), codec_int(c, &g->flow.skill);
  codec_int(c, &g->sim.tick);
  codec_u32(c, &g->sim.rng.state);
  for (int i = 0; i < LINEDEF_MAX; ++i)
    codec_bool(c, &g->sim.found[i]);
  io_nav(c, &g->sim.nav);
}

/**
 * @brief Transfer the movement of one sector
 *
 * @param c codec
 * @param m mover
 * @return none
 */
static void io_mover(codec_t *c, mover_t *m) {
  int state = (int)m->state;
  codec_int(c, &state), m->state = (move_t)state;
  codec_bool(c, &m->lift);
  codec_float(c, &m->goal), codec_float(c, &m->wait);
}

/**
 * @brief SECT: heights and movement of every sector
 *
 * @param c codec
 * @param g game
 * @return none
 */
static void io_sect(codec_t *c, game_t *g) {
  for (int i = 0; i < DEF_MAX; ++i) {
    codec_float(c, &g->sim.level.live[i].floor);
    codec_float(c, &g->sim.level.live[i].ceil);
    io_mover(c, &g->sim.level.movers[i]);
  }
}

/**
 * @brief Transfer a direction or speed
 *
 * @param c codec
 * @param v vector
 * @return none
 */
static void io_vector(codec_t *c, Vector3 *v) {
  codec_float(c, &v->x), codec_float(c, &v->y), codec_float(c, &v->z);
}

/**
 * @brief Transfer one enemy, item or projectile
 *
 * @param c codec
 * @param e thing
 * @return none
 */
static void io_ent(codec_t *c, ent_t *e) {
  int kind = (int)e->kind;
  codec_int(c, &kind), e->kind = (kind_t)kind;
  codec_float(c, &e->pos.x), codec_float(c, &e->pos.y), codec_float(c, &e->z);
  io_vector(c, &e->vel), codec_float(c, &e->hp), codec_float(c, &e->damage);
  codec_float(c, &e->timer), codec_float(c, &e->wind), codec_float(c, &e->hurt);
  codec_bool(c, &e->awake), codec_bool(c, &e->dead);
}

/**
 * @brief ENTS: every enemy, item and projectile
 *
 * @param c codec
 * @param g game
 * @return none
 */
static void io_ents(codec_t *c, game_t *g) {
  for (int i = 0; i < ENT_MAX; ++i)
    io_ent(c, &g->sim.ents[i]);
}

/**
 * @brief STAT: level counters and totals of the run
 *
 * @param c codec
 * @param g game
 * @return none
 */
static void io_stat(codec_t *c, game_t *g) {
  io_tally(c, &g->sim.tally);
  io_tally(c, &g->flow.total);
  codec_int(c, &g->flow.ticks);
}

// Chunk names and their functions, in file order.
static const char NAMES[CHUNKS][5] = {"PLYR", "WRLD", "SECT", "ENTS", "STAT"};
static const chunk_fn FUNCS[CHUNKS] = {io_plyr, io_wrld, io_sect, io_ents,
                                       io_stat};

/**
 * @brief Transfer four letters and check them when reading
 *
 * @param c codec
 * @param name expected letters
 * @return none
 */
static void io_name(codec_t *c, const char *name) {
  uint32_t want = 0;
  for (int i = 0; i < 4; ++i)
    want |= (uint32_t)(unsigned char)name[i] << (8 * i);
  uint32_t got = want;
  codec_u32(c, &got);
  c->ok = c->ok && got == want;
}

/**
 * @brief Transfer the header: magic, version, flags and chunk count
 *
 * @param c codec
 * @return none
 */
static void io_header(codec_t *c) {
  uint16_t version = SAVE_VERSION, flags = 0;
  uint32_t count = CHUNKS;
  io_name(c, "KENG");
  codec_u16(c, &version), codec_u16(c, &flags), codec_u32(c, &count);
  c->ok = c->ok && version == SAVE_VERSION && count == CHUNKS;
}

/**
 * @brief Fill in the size of a chunk, or compare it when reading
 *
 * @param c codec after the content
 * @param mark codec at the size field
 * @param size size found in the file, used when reading
 * @return none
 */
static void close_chunk(codec_t *c, codec_t *mark, uint32_t size) {
  uint32_t used = (uint32_t)(c->pos - mark->pos - 4);
  if (c->writing)
    codec_u32(mark, &used);
  else
    c->ok = c->ok && used == size;
}

/**
 * @brief Transfer one chunk: name, size and content
 *
 * The size is written as 0 first and filled in when the content is known.
 *
 * @param c codec
 * @param g game
 * @param i chunk number
 * @return none
 */
static void io_chunk(codec_t *c, game_t *g, int i) {
  io_name(c, NAMES[i]);
  codec_t mark = *c;
  uint32_t size = 0;
  codec_u32(c, &size), FUNCS[i](c, g);
  close_chunk(c, &mark, size);
}

/**
 * @brief Transfer a whole file without its checksum
 *
 * @param g game
 * @param size bytes that may be used
 * @param writing direction
 * @return bytes used, 0 on failure
 */
static size_t io_game(game_t *g, size_t size, bool writing) {
  codec_t c = {bytes, size, 0, writing, true};
  io_header(&c);
  for (int i = 0; i < CHUNKS; ++i)
    io_chunk(&c, g, i);
  return c.ok ? c.pos : 0;
}

/**
 * @brief Write the buffer to a new file and put it in place of the old one
 *
 * @param path file
 * @param size bytes to write
 * @return true on success
 */
static bool store(const char *path, size_t size) {
  const char *temp = TextFormat("%s.tmp", path);
  FILE *f = path[0] != '\0' ? fopen(temp, "wb") : NULL;
  if (f == NULL)
    return false;
  bool ok = fwrite(bytes, 1, size, f) == size;
  return fclose(f) == 0 && ok && paths_replace(temp, path);
}

bool save_write(const char *path, const flow_t *f, const sim_t *s) {
  work.flow = *f, work.sim = *s;
  size_t n = io_game(&work, SAVE_MAX - 4, true);
  codec_t end = {bytes, SAVE_MAX, n, true, n > 0};
  uint32_t crc = codec_crc(bytes, n);
  codec_u32(&end, &crc);
  return end.ok && store(path, end.pos);
}

uint32_t save_sum(const sim_t *s) {
  memset(&work.flow, 0, sizeof(work.flow)), work.sim = *s;
  return codec_crc(bytes, io_game(&work, SAVE_MAX - 4, true));
}

/**
 * @brief Read a file into the buffer
 *
 * @param path file
 * @return bytes read, 0 when missing
 */
static size_t slurp(const char *path) {
  FILE *f = fopen(path, "rb");
  if (f == NULL)
    return 0;
  size_t n = fread(bytes, 1, SAVE_MAX, f);
  return fclose(f) == 0 ? n : 0;
}

/**
 * @brief Read a file and check its checksum
 *
 * @param path file
 * @return bytes before the checksum, 0 when missing or damaged
 */
static size_t fetch(const char *path) {
  size_t n = slurp(path);
  codec_t end = {bytes, n, n - 4, false, n > 4};
  uint32_t crc = 0;
  codec_u32(&end, &crc);
  return end.ok && crc == codec_crc(bytes, n - 4) ? n - 4 : 0;
}

/**
 * @brief Whether a point lies on the map
 *
 * @param m map
 * @param p point
 * @return true inside
 */
static bool on_map(const tiled_map_t *m, Vector2 p) {
  return p.x >= 0.0f && p.y >= 0.0f && p.x < (float)m->width &&
         p.y < (float)m->height;
}

/**
 * @brief Whether one thing can exist
 *
 * @param m map
 * @param e thing
 * @return false for unknown kinds, places off the map and absurd speeds
 */
static bool sane_ent(const tiled_map_t *m, const ent_t *e) {
  return e->kind >= K_NONE && e->kind < K_COUNT && on_map(m, e->pos) &&
         fabsf(e->vel.x) <= SPEED_MAX && fabsf(e->vel.y) <= SPEED_MAX &&
         fabsf(e->vel.z) <= SPEED_MAX;
}

/**
 * @brief Whether every thing in the level can exist
 *
 * @param s simulation
 * @return true when all are fine
 */
static bool sane_ents(const sim_t *s) {
  for (const ent_t *e = s->ents; e < s->ents + ENT_MAX; ++e)
    if (!sane_ent(&s->level.map, e))
      return false;
  return true;
}

/**
 * @brief Whether every sector moves in a known way
 *
 * @param l level
 * @return true when all are fine
 */
static bool sane_movers(const level_t *l) {
  for (int i = 0; i < DEF_MAX; ++i)
    if (l->movers[i].state < MOVE_NONE || l->movers[i].state > MOVE_BACK)
      return false;
  return true;
}

/**
 * @brief Whether a decoded game can be played
 *
 * @param g game
 * @return true when nothing is impossible
 */
static bool sane(const game_t *g) {
  return sane_player(&g->sim.player) && sane_ents(&g->sim) &&
         (!g->flow.carrying || sane_player(&g->flow.carry)) &&
         on_map(&g->sim.level.map, g->sim.player.pos) &&
         sane_movers(&g->sim.level) && g->sim.tick >= 0;
}

/**
 * @brief Decode the buffer into the work game
 *
 * The first pass finds the level number, then the map is loaded, and the
 * second pass puts everything that moves into it.
 *
 * @param n bytes before the checksum
 * @return true when the game can be played
 */
static bool decode(size_t n) {
  memset(&work, 0, sizeof(work));
  if (io_game(&work, n, false) != n || !flow_enter(&work.flow, &work.sim))
    return false;
  return io_game(&work, n, false) == n && sane(&work);
}

bool save_read(const char *path, flow_t *f, sim_t *s) {
  size_t n = fetch(path);
  if (n == 0 || !decode(n))
    return false;
  *f = work.flow, *s = work.sim;
  return true;
}

const char *save_path(int slot) {
  static char path[64];
  const char *id = campaign_now()->id, *dash = id[0] != '\0' ? "-" : "";
  snprintf(path, sizeof(path), "%s%sslot%d.sav", id, dash, slot + 1);
  return path;
}
```

```c
// src/shell.h
#ifndef SHELL_H
#define SHELL_H

#include <stdbool.h>

// Most rows in one menu.
#define ROWS_MAX 10

/**
 * @brief Screens
 */
typedef enum {
  SCR_TITLE,   // First menu.
  SCR_SKILL,   // Choice of difficulty.
  SCR_LOAD,    // Slots to load.
  SCR_SAVE,    // Slots to save.
  SCR_OPTIONS, // Options.
  SCR_KEYS,    // Keys.
  SCR_PAUSE,   // Menu over a stopped game.
  SCR_DEAD,    // The player lost.
  SCR_PACKS,   // Choice of the campaign.
  SCR_INTRO,   // Story.
  SCR_PLAY,    // The game.
  SCR_TALLY,   // Results of a level.
  SCR_ENDING,  // Results of the run.
  SCR_CREDITS, // Who made the game.
  SCR_COUNT,   // Number of screens.
} screen_t;

/**
 * @brief Work the game must do after an input
 */
typedef enum {
  CMD_NONE,   // Nothing.
  CMD_NEW,    // Start a run, the row is the difficulty.
  CMD_LOAD,   // Load the slot of the row.
  CMD_SAVE,   // Save to the slot of the row.
  CMD_RETRY,  // Start the level again.
  CMD_CHANGE, // Change the option of the row by step.
  CMD_BIND,   // Wait for a new key for the row.
  CMD_PACK,   // Choose the campaign of the row, 0 is the main one.
  CMD_DEMO,   // Watch the demo of the last level.
  CMD_QUIT,   // Close the program.
} command_t;

/**
 * @brief Menu keys pressed on one frame
 */
typedef struct {
  int move;   // 1 down, -1 up.
  int step;   // 1 right, -1 left.
  bool enter; // Confirm.
  bool back;  // Go back.
} press_t;

/**
 * @brief One row of a menu
 */
typedef struct {
  const char *text;  // Text, NULL ends the menu.
  screen_t to;       // Screen after Enter.
  command_t command; // Work after Enter.
} row_t;

/**
 * @brief Current screen and row
 */
typedef struct {
  screen_t screen; // Current screen.
  int pick;        // Current row.
  bool playing;    // A game is running behind the menus.
} shell_t;

/**
 * @brief Go to a screen and pick its first row
 *
 * @param s shell
 * @param to screen
 * @return none
 */
void shell_go(shell_t *s, screen_t to);

/**
 * @brief Handle one frame of input on a menu screen
 *
 * @param s shell
 * @param p keys
 * @param row receives the row the command belongs to
 * @return command for the game
 */
command_t shell_input(shell_t *s, press_t p, int *row);

/**
 * @brief Screen that follows a page without a menu
 *
 * @param s intro, results, ending or credits
 * @return SCR_PLAY, SCR_CREDITS or SCR_TITLE
 */
screen_t shell_next(screen_t s);

/**
 * @brief Rows of a screen
 *
 * @param s screen
 * @param count receives the number of rows, 0 for screens without a menu
 * @return first row
 */
const row_t *shell_rows(screen_t s, int *count);

/**
 * @brief Title of a screen
 *
 * @param s screen
 * @return text, empty for screens without a menu
 */
const char *shell_title(screen_t s);

#endif // SHELL_H
```

```c
// src/shell.c
#include "shell.h"
#include "menu.h"
#include <stddef.h>

// Rows of every menu screen.
static const row_t ROWS[SCR_COUNT][ROWS_MAX + 1] = {
    [SCR_TITLE] = {{"New game", SCR_SKILL, CMD_NONE},
                   {"Load game", SCR_LOAD, CMD_NONE},
                   {"Map packs", SCR_PACKS, CMD_NONE},
                   {"Watch demo", SCR_TITLE, CMD_DEMO},
                   {"Options", SCR_OPTIONS, CMD_NONE},
                   {"Credits", SCR_CREDITS, CMD_NONE},
                   {"Quit", SCR_TITLE, CMD_QUIT}},
    [SCR_SKILL] = {{"Easy", SCR_INTRO, CMD_NEW},
                   {"Normal", SCR_INTRO, CMD_NEW},
                   {"Hard", SCR_INTRO, CMD_NEW}},
    [SCR_LOAD] = {{"Slot 1", SCR_LOAD, CMD_LOAD},
                  {"Slot 2", SCR_LOAD, CMD_LOAD},
                  {"Slot 3", SCR_LOAD, CMD_LOAD}},
    [SCR_SAVE] = {{"Slot 1", SCR_SAVE, CMD_SAVE},
                  {"Slot 2", SCR_SAVE, CMD_SAVE},
                  {"Slot 3", SCR_SAVE, CMD_SAVE}},
    [SCR_OPTIONS] = {{"Volume", SCR_OPTIONS, CMD_NONE},
                     {"Mouse speed", SCR_OPTIONS, CMD_NONE},
                     {"View angle", SCR_OPTIONS, CMD_NONE},
                     {"Fullscreen", SCR_OPTIONS, CMD_NONE},
                     {"Keys", SCR_KEYS, CMD_NONE}},
    [SCR_KEYS] = {{"Forward", SCR_KEYS, CMD_BIND},
                  {"Backward", SCR_KEYS, CMD_BIND},
                  {"Step left", SCR_KEYS, CMD_BIND},
                  {"Step right", SCR_KEYS, CMD_BIND},
                  {"Turn left", SCR_KEYS, CMD_BIND},
                  {"Turn right", SCR_KEYS, CMD_BIND},
                  {"Fire", SCR_KEYS, CMD_BIND},
                  {"Use", SCR_KEYS, CMD_BIND}},
    [SCR_PAUSE] = {{"Resume", SCR_PLAY, CMD_NONE},
                   {"Save game", SCR_SAVE, CMD_NONE},
                   {"Load game", SCR_LOAD, CMD_NONE},
                   {"Options", SCR_OPTIONS, CMD_NONE},
                   {"Leave game", SCR_TITLE, CMD_NONE}},
    [SCR_DEAD] = {{"Try again", SCR_PLAY, CMD_RETRY},
                  {"Load game", SCR_LOAD, CMD_NONE},
                  {"Leave game", SCR_TITLE, CMD_NONE}},
    [SCR_PACKS] = {{"Main campaign", SCR_PACKS, CMD_PACK},
                   {"Pack 1", SCR_PACKS, CMD_PACK},
                   {"Pack 2", SCR_PACKS, CMD_PACK},
                   {"Pack 3", SCR_PACKS, CMD_PACK},
                   {"Pack 4", SCR_PACKS, CMD_PACK},
                   {"Pack 5", SCR_PACKS, CMD_PACK}},
};
// Titles of the menu screens.
static const char *const TITLES[SCR_COUNT] = {
    [SCR_TITLE] = "kENGINE",   [SCR_SKILL] = "How brave?",
    [SCR_LOAD] = "Load game",  [SCR_SAVE] = "Save game",
    [SCR_OPTIONS] = "Options", [SCR_KEYS] = "Keys",
    [SCR_PAUSE] = "Paused",    [SCR_DEAD] = "You died",
    [SCR_PACKS] = "Map packs"};

const row_t *shell_rows(screen_t s, int *count) {
  *count = 0;
  while (ROWS[s][*count].text != NULL)
    ++*count;
  return ROWS[s];
}

const char *shell_title(screen_t s) {
  return TITLES[s] == NULL ? "" : TITLES[s];
}

screen_t shell_next(screen_t s) {
  if (s == SCR_ENDING)
    return SCR_CREDITS;
  return s == SCR_CREDITS ? SCR_TITLE : SCR_PLAY;
}

void shell_go(shell_t *s, screen_t to) {
  s->screen = to, s->pick = 0;
  if (to == SCR_PLAY || to == SCR_TITLE || to == SCR_DEAD)
    s->playing = to == SCR_PLAY;
}

/**
 * @brief Screen that Escape leads to
 *
 * @param s shell
 * @return screen
 */
static screen_t parent(const shell_t *s) {
  if (s->screen == SCR_KEYS)
    return SCR_OPTIONS;
  if (s->screen == SCR_PAUSE)
    return SCR_PLAY;
  return s->playing ? SCR_PAUSE : SCR_TITLE;
}

/**
 * @brief Follow the picked row
 *
 * @param s shell
 * @param r row
 * @return command of the row
 */
static command_t follow(shell_t *s, const row_t *r) {
  if (r->to != s->screen)
    shell_go(s, r->to);
  return r->command;
}

/**
 * @brief Whether the left and right keys change an option
 *
 * @param s shell
 * @param p keys
 * @return CMD_CHANGE or CMD_NONE
 */
static command_t change(const shell_t *s, press_t p) {
  return s->screen == SCR_OPTIONS && p.step != 0 ? CMD_CHANGE : CMD_NONE;
}

command_t shell_input(shell_t *s, press_t p, int *row) {
  int count;
  const row_t *rows = shell_rows(s->screen, &count);
  *row = s->pick = menu_move(s->pick, count, p.move);
  if (p.back)
    shell_go(s, parent(s));
  return p.enter && !p.back ? follow(s, &rows[s->pick]) : change(s, p);
}
```

```c
// tests/demo_test.c
#include "bot.h"
#include "mods.h"
#include "tape.h"
#include "raylib.h"
#include "savegame.h"
#include <assert.h>
#include <string.h>

// Files of the test.
#define GOOD "build/good.dem"
#define BAD "build/bad.dem"
#define MODS "build/demo_mods"
// Places in a file: format, version, campaign, map, level, first command.
#define AT_FORMAT 4
#define AT_GAME 6
#define AT_CAMPAIGN 54
#define AT_MAP 102
#define AT_LEVEL 106
#define AT_SKILL 110
// Number of damaged copies that are tried.
#define COPIES 300

// Run and level while recording, and while watching.
static flow_t flow;
static sim_t sim, again;
static bot_t bot;
// Checksum of the level after every hundredth step.
static uint32_t marks[400];
// Bytes of the good demo.
static unsigned char *good;
static int good_size;
// A demo that is made by hand.
static demo_t small;

/**
 * @brief Let the bot play one step while the tape records
 *
 * @param none
 * @return none
 */
static void record_step(void) {
  cmd_t c = bot_think(&bot, &sim);
  assert(tape_step(&c)), sim_tick(&sim, &c);
  if (sim.tick % 100 == 0)
    marks[sim.tick / 100] = save_sum(&sim);
}

/**
 * @brief Record the current level of the run
 *
 * @param none
 * @return none
 */
static void record(void) {
  bot = (bot_t){0}, tape_record(&flow);
  assert(flow_enter(&flow, &sim));
  while (sim.status == SIM_PLAYING)
    record_step();
  assert(tape_end(&sim, GOOD)[0] == '\0');
}

/**
 * @brief Watch the whole demo and compare it with the marks on the way
 *
 * @param none
 * @return none
 */
static void replay(void) {
  for (cmd_t c; tape_step(&c);) {
    sim_tick(&again, &c);
    assert(again.tick % 100 || marks[again.tick / 100] == save_sum(&again));
  }
}

/**
 * @brief Watch what was recorded last
 *
 * @param none
 * @return none
 */
static void compare(void) {
  flow_t f;
  assert(tape_watch(GOOD, &f, &again) == DEMO_OK && tape_watching());
  assert(f.level == flow.level && f.skill == flow.skill), replay();
  assert(again.tick == sim.tick && save_sum(&again) == save_sum(&sim));
  assert(strcmp(tape_end(&again, ""), "The demo has ended") == 0);
}

/**
 * @brief Two levels, the second one with weapons from the first
 *
 * @param none
 * @return none
 */
static void test_exact(void) {
  flow_new(&flow, 1);
  for (int i = 0; i < 2; ++i, flow_finish(&flow, &sim)) {
    record(), compare();
    printf("demo: %d steps in %d bytes, the same on every mark\n", sim.tick,
           GetFileLength(GOOD));
  }
}

/**
 * @brief Keep a changed copy of the good demo, with a correct checksum
 *
 * @param at place of the change
 * @param bytes new bytes
 * @param n number of bytes
 * @return none
 */
static void forge(int at, const void *bytes, int n) {
  unsigned char *copy = LoadFileData(GOOD, &good_size);
  memcpy(copy + at, bytes, (size_t)n);
  uint32_t sum = codec_crc(copy, (size_t)good_size - 4);
  codec_t c = {copy, (size_t)good_size, (size_t)good_size - 4, true, true};
  codec_u32(&c, &sum);
  assert(SaveFileData(BAD, copy, good_size)), UnloadFileData(copy);
}

/**
 * @brief Expect that the changed copy is refused, and nothing else changes
 *
 * @param why expected reason
 * @return none
 */
static void refused(demo_state_t why) {
  flow_t f = {.level = 77};
  assert(tape_watch(BAD, &f, &again) == why && !tape_watching());
  assert(campaign_now()->id[0] == '\0' && demo_text(why)[0] != '\0');
}

/**
 * @brief A demo names its format, its game, its campaign and its map
 *
 * @param none
 * @return none
 */
static void test_names(void) {
  forge(AT_FORMAT, "\2", 1), refused(DEMO_OLD);
  forge(AT_GAME, "9", 1), refused(DEMO_GAME);
  forge(AT_CAMPAIGN, "x", 1), refused(DEMO_LEVEL);
  forge(AT_MAP, "\1\2\3\4", 4), refused(DEMO_MAP);
}

/**
 * @brief A level and a difficulty that do not exist are refused
 *
 * @param none
 * @return none
 */
static void test_level(void) {
  const int far = 6, wild = 3;
  forge(AT_LEVEL, &far, 4), refused(DEMO_LEVEL);
  forge(AT_SKILL, &wild, 4), refused(DEMO_DAMAGED);
}

/**
 * @brief Make a mod with a map that has one more line break than the original
 *
 * @param none
 * @return none
 */
static void make_mod(void) {
  char *text = LoadFileText("assets/maps/level2.json");
  assert(text && MakeDirectory(MODS "/a/maps") == 0);
  FILE *f = fopen(MODS "/a/maps/level2.json", "wb");
  assert(f && fputs(text, f) >= 0 && fputs("\n", f) >= 0 && fclose(f) == 0);
  UnloadFileText(text);
}

/**
 * @brief A mod that changes the map makes the demo useless
 *
 * @param none
 * @return none
 */
static void test_mod(void) {
  make_mod(), forge(0, "K", 1);
  assert(mods_open(MODS, NULL) == 1), refused(DEMO_MAP), mods_close();
  assert(tape_watch(BAD, &flow, &again) == DEMO_OK), tape_off();
}

/**
 * @brief Try the good demo with one changed byte, and cut off at one place
 *
 * @param at place
 * @return none
 */
static void damage(int at) {
  good[at] ^= 0x10, SaveFileData(BAD, good, good_size), good[at] ^= 0x10;
  refused(DEMO_DAMAGED);
  SaveFileData(BAD, good, at), refused(DEMO_DAMAGED);
}

/**
 * @brief Every damage is noticed
 *
 * @param none
 * @return none
 */
static void test_damage(void) {
  good = LoadFileData(GOOD, &good_size);
  for (int i = 0; i < COPIES; ++i)
    damage((int)((long long)good_size * i / COPIES));
  UnloadFileData(good), remove(BAD), refused(DEMO_MISSING);
  printf("demo: %d damaged copies are refused\n", COPIES * 2);
}

/**
 * @brief Store a demo of the first level with one command
 *
 * @param forward walking of the command
 * @return none
 */
static void one_step(float forward) {
  cmd_t c = {.forward = forward};
  flow_new(&flow, 1), assert(flow_enter(&flow, &sim));
  demo_start(&small, &flow), assert(demo_add(&small, &c));
  assert(demo_save(&small, &sim, BAD));
}

/**
 * @brief Commands that no key can give are refused, others end differently
 *
 * @param none
 * @return none
 */
static void test_commands(void) {
  cmd_t c;
  one_step(9.0f), refused(DEMO_DAMAGED), one_step(-1.0f);
  assert(tape_watch(BAD, &flow, &again) == DEMO_OK && tape_step(&c));
  assert(c.forward == -1.0f), sim_tick(&again, &c), assert(!tape_step(&c));
  assert(strcmp(tape_end(&again, ""), "It ended differently!") == 0);
}

/**
 * @brief Expect that the next command of the small demo is a certain one
 *
 * @param in command
 * @return none
 */
static void expect(const cmd_t *in) {
  cmd_t out;
  assert(demo_next(&small, &out) && out.weapon == in->weapon);
  assert(memcmp(&out, in, 4 * sizeof(float)) == 0);
  assert(out.fire == in->fire && out.use == in->use);
}

/**
 * @brief Every bit of a command comes back, that of -0 too
 *
 * @param none
 * @return none
 */
static void test_bits(void) {
  cmd_t in[] = {{0.5f, -1, 1e-30f, 3, 1, 0, 4}, {-0.0f, 0, 0, 0, 0, 1, 0}, {0}};
  demo_start(&small, &flow);
  for (int i = 0; i < 3; ++i)
    assert(demo_add(&small, &in[i]));
  assert(small.size == 18 + 18 + 6), demo_rewind(&small);
  expect(&in[0]), expect(&in[1]), expect(&in[2]);
}

/**
 * @brief A tape that is full says so, after more than ten minutes
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  cmd_t c = {0};
  int steps = 0;
  for (demo_start(&small, &flow); demo_add(&small, &c); ++steps)
    c.turn = c.tilt = c.forward = (float)(steps % 2);
  assert(steps > 60 * 60 * 10 && steps <= DEMO_STEPS);
  demo_rewind(&small), small.head.steps = 0, assert(!demo_next(&small, &c));
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_exact(), test_names(), test_level(), test_mod();
  test_damage(), test_commands(), test_bits(), test_full();
  printf("demo: every test passed\n");
  return 0;
}
```

```c
// tools/botdemo.c
#include "bot.h"
#include "raylib.h"
#include "tape.h"
#include <stdlib.h>

// Longest level, ten minutes.
#define STEPS_MAX (10 * 60 * 60)

// Run, level and player.
static flow_t flow;
static sim_t sim;
static bot_t bot;

/**
 * @brief Let the bot play one step while the tape records
 *
 * @param none
 * @return true while the level goes on
 */
static bool play_step(void) {
  cmd_t c = bot_think(&bot, &sim);
  tape_step(&c), sim_tick(&sim, &c);
  return sim.status == SIM_PLAYING && sim.tick < STEPS_MAX;
}

/**
 * @brief Record one level of the campaign
 *
 * @param path file for the demo
 * @return true when the bot reached the exit
 */
static bool record(const char *path) {
  bot = (bot_t){0}, tape_record(&flow);
  if (!flow_enter(&flow, &sim))
    return false;
  while (play_step())
    ;
  return tape_end(&sim, path), sim.status == SIM_DONE;
}

/**
 * @brief Play up to a level, and keep the demo of the last one
 *
 * @param argc number of words on the command line
 * @param argv program, file, and number of the level from 1
 * @return exit code
 */
int main(int argc, char **argv) {
  const char *path = argc > 1 ? argv[1] : "build/bot.dem";
  int last = argc > 2 ? atoi(argv[2]) : 1;
  SetTraceLogLevel(LOG_WARNING), flow_new(&flow, 1);
  while (flow.level < last && record(path))
    flow_finish(&flow, &sim);
  return printf("botdemo: %d steps\n", sim.tick), flow.level != last;
}
```

`changes.txt`:

```text
# What changed for the player. The newest version comes first.
# Every change begins with new, changed or fixed.
version 1.1.0
new: A folder with mods can replace pictures, sounds and maps.
new: Map packs bring campaigns of their own, and The Annex is the first.
new: Every level is recorded, and the last one can be watched as a demo.
changed: The reusable part of the game is a library of its own.
version 1.0.0
new: The screen shakes and flashes red when you are hurt.
new: A short white flash shows that you picked something up.
new: Sparks fly where a shot lands.
new: You hear your own footsteps.
new: Credits roll after the ending and from the title menu.
changed: The window title shows the version.
fixed: A lift could rise under one shoulder and trap you.
version 0.9.0
new: Six levels, from The Gatehouse to The Warden.
new: Four weapons and seven kinds of enemies.
new: Three difficulties: easy, normal and hard.
new: Three save slots.
new: Options for volume, mouse speed, view angle and fullscreen.
new: Every key can be changed.
```

```make
# Makefile
# Compiler: clang when available, otherwise the system C compiler
CC := $(if $(shell command -v clang 2>/dev/null),clang,cc)
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic

# raylib location: Homebrew on macOS, pkg-config elsewhere
RAYLIB ?= $(shell brew --prefix raylib 2>/dev/null)
INCLUDES := $(if $(RAYLIB),-I$(RAYLIB)/include,$(shell pkg-config --cflags raylib))
LDFLAGS := $(if $(RAYLIB),-L$(RAYLIB)/lib -lraylib,$(shell pkg-config --libs raylib)) -lm

# On macOS: put raylib into the program, and name the parts of macOS it uses
ifeq ($(shell uname -s),Darwin)
  ARCHIVE := $(wildcard $(RAYLIB)/lib/libraylib.a)
  PARTS := OpenGL Cocoa IOKit QuartzCore CoreAudio CoreVideo
endif
ifneq ($(ARCHIVE),)
  LDFLAGS := $(ARCHIVE) $(foreach p,$(PARTS),-framework $(p))
  # Oldest macOS that this raylib was built for
  MACOS_MIN ?= $(shell otool -l $(ARCHIVE) | awk '/minos/ {print $$2; exit}')
endif
ifneq ($(MACOS_MIN),)
  LDFLAGS += -mmacosx-version-min=$(MACOS_MIN)
  # Object files are made for the same system as the program they end up in
  INCLUDES += -mmacosx-version-min=$(MACOS_MIN)
endif

# On macOS: the icon in the Dock is set through the Objective-C library
ifeq ($(shell uname -s),Darwin)
  LDFLAGS += -lobjc
endif

# The modules of the library. They know nothing about the game.
ENGINE := appicon codec frametime health json laps level manifest memuse \
  menu mover panel path paths prof rng safepath \
  sectors shape stopwatch textfile ticker tiledmap world

# The modules of the second game, Lantern Cave
SECOND := cave dig guide lantern lantern_main run scene

# Sources of the game, and an object file for each of them
SRC := $(wildcard src/*.c)
HEADERS := $(wildcard src/*.h)
GAME := $(filter-out $(ENGINE:%=src/%.c) $(SECOND:%=src/%.c),$(SRC))
OBJ := $(GAME:src/%.c=build/game/%.o)

# The library, and the only headers its users see
KLIB := build/libkengine.a
PUBLIC := build/include/kengine.h $(ENGINE:%=build/include/%.h)

# The second game: its objects see their own headers and those of the library
CAVEOBJ := $(SECOND:%=build/second/%.o)
CAVELIB := $(filter-out build/second/lantern_main.o,$(CAVEOBJ)) $(KLIB)
CAVEHEADERS := $(patsubst %,src/%.h,$(filter-out lantern_main,$(SECOND)))

# LIB is everything a test may use, without the window code
LIB := $(filter-out build/game/main.o build/game/game.o,$(OBJ)) $(KLIB)

# Words for the linker that take every module, whether it is used or not
ifeq ($(shell uname -s),Darwin)
  WHOLE := -Wl,-force_load,$(KLIB)
else
  WHOLE := -Wl,--whole-archive $(KLIB) -Wl,--no-whole-archive
endif

# Programs that are not the game. HELPERS are parts of every tool.
HELPERS := tools/canvas.c tools/replay.c tools/oldwalls.c
TESTS := $(patsubst tests/%.c,build/%,$(wildcard tests/*_test.c))
TOOLS := $(patsubst tools/%.c,build/%,$(filter-out $(HELPERS),$(wildcard tools/*.c)))
CANVAS_LIBS := $(if $(filter Darwin,$(shell uname -s)),-framework OpenGL)

# Tools that measure this computer; they need up to a minute
MEASURE := build/frames build/memory build/loadtime \
  build/shares build/profile build/compare build/goals

# Executable (Windows needs the .exe suffix)
ifeq ($(OS),Windows_NT)
  BIN := kengine.exe
  CAVE := lantern.exe
else
  BIN := kengine
  CAVE := lantern
endif

# The application folder, and the folders inside it
APP := build/kENGINE.app
CONTENTS := $(APP)/Contents
# Tools that belong to packing
PACKING := build/apidoc build/mkplist build/iconinfo build/libcheck build/parcel

# The icon, and the picture it is made from
ICON := build/kENGINE.icns
PICTURE ?= ../../kENGINE.png

# A home folder for checks, so that no file of the player is touched
HOUSE := $(CURDIR)/build/home
TRIAL := env HOME="$(HOUSE)" XDG_DATA_HOME= APPDATA="$(HOUSE)"

# Phony targets
.PHONY: all clean run test reference library lantern-run report measure before review manifest release \
	check app doubleclick icon libs \
	sign gatekeeper zip

# Default target
all: $(BIN) $(CAVE)

# Executable rule
$(BIN): $(OBJ) $(KLIB)
	$(CC) $(CFLAGS) $(OBJ) $(KLIB) -o $(BIN) $(LDFLAGS)

# Folder for tests and tools, and those for the parts of the library
build build/game build/engine build/include build/second build/cave:
	mkdir -p $@

# Object rule for the game
$(OBJ): build/game/%.o: src/%.c $(HEADERS) | build/game
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# Header rule: the library comes with copies of its headers and no others
$(PUBLIC): build/include/%.h: src/%.h | build/include
	cp $< $@

# Object rule for the library. A copy is compiled in a folder without any other
# header, so a module that needs the game cannot be compiled at all.
$(ENGINE:%=build/engine/%.o): build/engine/%.o: src/%.c $(PUBLIC) | build/engine
	cp $< build/engine/$*.c
	$(CC) $(CFLAGS) $(INCLUDES) -Ibuild/include -c build/engine/$*.c -o $@

# Library rule: all object files in one file
$(KLIB): $(ENGINE:%=build/engine/%.o)
	rm -f $@
	ar rcs $@ $^

# Second game rules. Its headers are copied to a folder of their own, so an
# include of the first game cannot be found.
$(CAVEHEADERS:src/%=build/cave/%): build/cave/%.h: src/%.h | build/cave
	cp $< $@

$(CAVEOBJ): build/second/%.o: src/%.c $(CAVEHEADERS:src/%=build/cave/%) $(PUBLIC) \
	  | build/second
	cp $< build/second/$*.c
	$(CC) $(CFLAGS) $(INCLUDES) -Ibuild/cave -Ibuild/include \
	  -c build/second/$*.c -o $@

$(CAVE): $(CAVEOBJ) $(KLIB)
	$(CC) $(CFLAGS) $(CAVEOBJ) $(KLIB) -o $(CAVE) $(LDFLAGS)

build/cave_test: tests/cave_test.c $(CAVELIB)
	$(CC) $(CFLAGS) $(INCLUDES) -Ibuild/cave -Ibuild/include $< $(CAVELIB) -o $@ $(LDFLAGS)

build/caveshot: tools/caveshot.c tools/canvas.c $(CAVELIB)
	$(CC) $(CFLAGS) $(INCLUDES) -Ibuild/cave -Ibuild/include -Itools \
	  $< tools/canvas.c $(CAVELIB) -o $@ $(LDFLAGS) $(CANVAS_LIBS)

# Reference target: write docs/api.md again after a change in a header
reference: build/apidoc $(PUBLIC)
	mkdir -p docs
	./build/apidoc docs/api.md $(PUBLIC)

# Library target
library: $(KLIB)

# Proof rule: this test sees the library only, and takes all of it
build/engine_test: tests/engine_test.c $(KLIB)
	$(CC) $(CFLAGS) $(INCLUDES) -Ibuild/include $< $(WHOLE) -o $@ $(LDFLAGS)

# Test rule (no window is opened)
build/%_test: tests/%_test.c $(LIB) $(HEADERS) | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc $< $(LIB) -o $@ $(LDFLAGS)

# Tool rule (no window is opened)
build/%: tools/%.c $(HELPERS) $(LIB) $(HEADERS) | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc -Itools $< $(HELPERS) $(LIB) -o $@ $(LDFLAGS) $(CANVAS_LIBS)

# Test target, in a home of its own: every test in C, then the scripts
test: $(TESTS) $(BIN) $(CAVE) build/manifest build/relnotes build/apidoc
	@for t in $(TESTS); do $(TRIAL) ./$$t || exit 1; done
	@$(TRIAL) sh tests/missing_test.sh
	@$(TRIAL) sh tests/build_test.sh
	@$(TRIAL) sh tests/loaders_test.sh
	@$(TRIAL) CC="$(CC)" sh tests/library_test.sh "$(INCLUDES)"
	@$(TRIAL) sh tests/reference_test.sh $(PUBLIC)
	@$(TRIAL) sh tests/modrun_test.sh
	@$(TRIAL) sh tests/lantern_test.sh

# Manifest target: write the list of files again after a change in assets/
manifest: build/manifest
	./build/manifest write

# Report target: run every tool that does not measure or pack
report: $(filter-out $(MEASURE) $(PACKING) build/review,$(TOOLS))
	@for t in $^; do ./$$t || exit 1; done

# Measure target: how fast is the game on this computer?
measure: $(MEASURE)
	@for t in $(MEASURE); do ./$$t || exit 1; done

# Before target: keep the results of today
before: build/review
	./build/review save

# Review target: compare the game with the results that were kept
review: build/review
	./build/review

# Release target. On a Mac: test, build, sign, zip, unpack elsewhere and start.
# On other systems build.sh makes the package.
ifeq ($(shell uname -s),Darwin)
release: test zip
	sh pack/trial.sh build/mac/*.zip
else
release:
	sh build.sh
endif

# Check target: try files and saving without a window, in a home of its own
check: $(BIN) | build
	mkdir -p "$(HOUSE)"
	$(TRIAL) ./$(BIN) --check

# Library target: no library may come from outside macOS (macOS)
libs: $(BIN) build/libcheck
	otool -L $(BIN) | ./build/libcheck

# Icon rule: ten pictures in one file (macOS)
$(ICON): $(PICTURE) pack/icon.sh | build
	sh pack/icon.sh $(PICTURE) $(ICON)

# Icon target: make the icon and list what is inside
icon: $(ICON) build/iconinfo
	./build/iconinfo

# App target: put program, assets and Info.plist into one folder (macOS)
app: $(BIN) build/mkplist icon libs
	rm -rf $(APP)
	mkdir -p $(CONTENTS)/MacOS $(CONTENTS)/Resources
	cp $(BIN) $(CONTENTS)/MacOS/kengine
	cp -R assets $(CONTENTS)/Resources/
	rm -f $(CONTENTS)/Resources/assets/sfx/build.sh
	cp $(ICON) $(CONTENTS)/Resources/
	./build/mkplist > $(CONTENTS)/Info.plist
	plutil -replace LSMinimumSystemVersion -string \
	  "$$(otool -l $(BIN) | awk '/minos/ {print $$2; exit}')" $(CONTENTS)/Info.plist
	plutil -lint $(CONTENTS)/Info.plist

# Sign target: seal the app without an identity, and check the seal
sign: app
	codesign --force --sign - $(APP)
	codesign --verify --strict --verbose=2 $(APP)

# Gatekeeper target: ask what another Mac would say; it says rejected
gatekeeper: sign
	-spctl --assess --verbose=2 $(APP)

# Zip target: one file to hand out, and its checksum
zip: sign build/parcel
	sh pack/zip.sh $(APP) build/mac

# Double-click target: let macOS open the app, and show what it printed
doubleclick: sign
	sh pack/doubleclick.sh $(APP)

# Run target
run: $(BIN)
	./$(BIN)

# Second game target
lantern-run: $(CAVE)
	./$(CAVE)

# Clean target
clean:
	rm -rf build $(BIN) $(CAVE)
```

## Build and run

Play one level with `make run`, go back to the title and choose "Watch demo". You see your own game again. The demo of the last level that you finished or lost is always kept as `last.dem` in the user folder. A level that you leave from the menu is not kept.

The bot can record as well, and a demo can be played without a window. That goes much faster:

```sh
make build/botdemo
./build/botdemo build/bot.dem 1
./kengine --demo build/bot.dem
```

```text
level 1, skill 1: 1728 steps, 8 kills, 100 health
demo: The demo has ended
```

Now change a single letter in the file:

```sh
cp build/bot.dem build/x.dem
printf 'X' | dd of=build/x.dem bs=1 seek=500 conv=notrunc
./kengine --demo build/x.dem
```

```text
demo: The demo is damaged
```

## Line by line

### `demo.c`: one step

`numbers` puts the addresses of the four numbers into an array, so that a loop can go over them. `to_bits` compares them with the step before and packs the answers and the buttons into 16 bits. Fire and forward changed, weapon 2 chosen: 1 + 16 + 2 * 64 = 145. `from_bits` takes the bits apart again.

`io_command` works in both directions, as everything with the codec from `0xCC` does. When it writes, it makes the bits first. When it reads, it gets them first. `io_numbers` then transfers the numbers that changed, and at the end this step becomes "the step before".

### `demo.c`: a whole level

`demo_start` clears the head, and `sign` fills in version, campaign, map, level and difficulty. `demo_add` appends a command and says no when the tape is full. `demo_next` reads one. `demo_rewind` goes back to the start.

`demo_enter` prepares a replay. It checks the version, looks for the campaign and calls `enter`, which compares the checksum of the map *before* the level is loaded. If anything fails, the campaign that was chosen before comes back. `demo_same` compares the end, and `demo_text` has a sentence for each result.

### `demofile.c`

`demo_save` and `demo_load` share one description of the file, `io_file`. It calls:

- `io_magic` for the letters `KDEM` and the number of the format
- `io_head` for the head, with `io_text` for names and `io_carry` for what you brought along
- `io_data` for the commands. It compares the promised size with what is really there *before* it copies

`store` writes a new file first and then puts it in place of the old one. `slurp` reads a file, `intact` compares the checksum, and `decode` looks at the content: `sane_head` at the beginning, `sane_commands` at every step.

### `tape.c`

The tape is what the game sees. It is off, records, or watches. `tape_record` and `tape_watch` switch it on, `tape_off` switches it off and brings back the campaign.

`tape_step` is the clever part. The game calls it in every step with the command from the keys:

| Mode | What happens to the command |
| --- | --- |
| off | nothing |
| record | it is written down |
| watch | it is replaced by the one from the demo |

So the loop of the game needs one new line. `tape_watching` and `tape_over` answer questions, and `tape_end` stores the demo or gives the `verdict`. `tape_report` plays without a window, and `print_end` prints the result.

### `sane.c`

`sane_player` was a part of `savegame.c` and is needed twice now. `sane_command` is new. Its limit for walking is 1.001 and not 1. The bot walked with a length of 1.0000001, a rounding error, and our first version called its demo damaged.

### `botdemo.c`

`play_step` asks the bot, tells the tape and does one step. `record` does that for a level, and `main` goes on to the level you want. Each level replaces the file, so the last one stays.

### What changed in `game.c`

`watch` starts a demo from the menu, and `execute_extra` and `obey` pass on the orders. `step` calls `tape_step`, and `show_step` makes sound and sparks. `check_demo` ends a demo, `check_play` does the pause as before. In `flow.c`, `flow_file` names the map, mods included, and `flow_map_sum` calculates its checksum. `save_sum` in `savegame.c` writes the level into memory as if it were a save, and takes the checksum of that.

## Under the hood

- **Exact on the same build.** Numbers with a decimal point are rounded, and another processor or another compiler may round the last digit differently. After a thousand steps this can become a missed shot. We can promise exact replays only for the same program on the same kind of computer. If it goes wrong, the checksum at the end tells you.
- **A new version refuses old demos.** That sounds hard, but it is honest. If a rocket flies faster now, the old commands miss.
- **Best tool for hunting bugs.** "It crashed somewhere in level 4" is a sad report. A demo shows the way there every single time.
- **Saved games end the tape.** If you load a save in the middle of a level, the demo would lack the beginning. So the tape is switched off.
- **A tape has an end.** At most 30 minutes or 1 megabyte. After that the game goes on, but without a recording.

## Testing

```text
demo: 1728 steps in 19351 bytes, the same on every mark
demo: 3155 steps in 34185 bytes, the same on every mark
demo: 600 damaged copies are refused
demo: every test passed
```

The bot plays two levels while the tape records. The test takes a checksum of the whole level after every 100th step and compares it during the replay. The second level matters: it begins with weapons from the first.

Then 300 bytes are changed, one at a time, and the file is cut off at 300 places. Every copy is refused. Forged files come next, with a correct checksum but another version, another campaign, a mod of the map, or an impossible command.

Six broken versions failed: no check of the checksum, of the map or of the version, 0 and -0 taken for equal, a player who arrives without the weapons, and a file whose commands nobody looks at. We also recorded a level in a hidden window, watched it there, and played the same file without a window. The result was the same.

## Common mistakes

- **Taking chance from the clock.** One `time(NULL)` inside the simulation, and no demo works.
- **Recording keys instead of commands.** Then a demo breaks when you change the keys in the options.
- **Using the length of the frame.** 60 pictures here and 144 there would give different games. That is why we have fixed steps.
- **Forgetting what the player brought along.** The first level replays well, the second does not.
- **Trusting a checksum against people.** It is good against accidents only.

## Checkpoint

Before moving on, check that you can say yes to each line:

- You watched your own game with "Watch demo".
- `./kengine --demo` ends with "The demo has ended".
- You can explain why a demo needs no pictures and no positions.
- You know the two bytes that every step needs, and what is in them.
- `make test` passes.

## Exercises

1. You stand still for ten seconds. How many bytes does the demo grow?
2. What are the bits of a step in which only "use" is pressed and no number changes?
3. Record a demo with `botdemo`, raise `VERSION_PATCH` in `version.h`, build the game and play the demo. What does it say, and why is that good?
4. Show the demo at double speed. What must change, and what must not?

## Answers

1. 600 steps with 2 bytes each: 1,200 bytes. In the first of them numbers may change to 0, which costs up to 16 bytes more.
2. 32, because "use" is bit 5.
3. "The demo is from another version of the game". The new version may behave differently, and nobody has to wonder about a strange replay.
4. Do two steps where there was one. The length of a step must stay 1/60 second, or the demo ends differently.

## What you learned

- A deterministic simulation can be replayed from its input alone.
- Store differences, and long recordings stay small.
- A recording must know what it belongs to.
- A checksum of the end proves the whole way.

## Next

A demo of an old version is refused. For saved games that would be cruel. In [Lesson 0xF6](chapter-0xF6-save-migration.md) old saves are carried over into the new version.
