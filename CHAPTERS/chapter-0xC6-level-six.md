# Lesson 0xC6 - Level Six

> **Before you start:** [Lesson 0xC5 - Level Five](chapter-0xC5-level-five.md)
>
> **Goal:** meet the last guard. The sixth level is one big room with one big enemy. He has 900 health, throws three fireballs at once when he is angry, and the exit stays locked while he lives. A test lets the bot beat him on all three difficulties.
>
> **Files:** [`lessons/0xC6-level-six/`](../lessons/0xC6-level-six/)

Controls: `WASD` walk, mouse or `Left` / `Right` turns, left click or `Left Ctrl` fires, `1` to `4` choose a weapon, `E` uses doors, `B` lets the bot play, `F1` `F2` `F3` choose the difficulty, `N` changes the map, `R` starts again, `Esc` quits.

By the end you will be able to explain what makes a boss different from a strong enemy, how an arena is built around one fight, and how to test that a door stays locked.

## What you need

- Lesson `0xC5` (level five) finished
- Lesson `0x92` for a first boss fight
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| boss | one strong enemy who guards something |
| arena | a room built for one fight |
| phase | a part of a fight with rules of its own |
| fan | several shots that leave at different angles |
| cover | something solid to stand behind |
| armory | a room full of weapons before a fight |
| health bar | a bar that shows how much health is left |

## The Warden's level, room by room

```
################################
################X###############
#############.......############
#############.......############
#############.......############
################D###############
####+......................r####
####........................####
####..i..................i..####
####............B...........####
####.....##..........##.....####
####.....##..........##.....####
####.........,,,,,,.........####
####.........,,,,,,.........####
####.w.......,,,,,,.........####
####r........,,,a,,........n####
####.........,,,,,,.........####
####.........,,,,,,.........####
####........................####
####.....##..........##.....####
####.....##..........##.....####
####........................####
####........................####
####........................####
####+..s................s..+####
###############DD###############
############+......a############
############.S.C.L..############
############........############
############...P....############
############s.n..r.r############
################################
```

32 x 32 cells, 505 open, 4 enemies and 18 items. There is no key and no secret. Three rooms in a row, from the bottom to the top:

- **Armory** (8 x 5). You start here with all three big weapons in front of you, 14 rockets, bullets, shells, a medkit and armor. Nothing can reach you. Such a room tells you what is coming better than any text. It also means that the level can be won by a player who arrives with a pistol.
- **Arena** (24 x 19), behind a door two cells wide. The Warden stands far away at the other end. Four pillars of 2 x 2 cells stand around the middle. They are your cover. The low stage in the center is half a unit high: a good place to shoot from and a bad place to stay. Medkits lie in three corners and rockets in the fourth, so running in a circle always leads to help. Two imps and a warlock keep you from standing still.
- **Gate room** (7 x 3), behind the north door, with the exit and its metal plate. You can get here while the Warden lives, and then you find out why he is called that.

The walk from the start to the exit is 29 cells, 5.8 seconds. It is the shortest of the campaign. All the rest of the time is the fight.

## What makes him a boss

| | warlock | Warden |
| --- | --- | --- |
| health | 110 | 900 |
| width, height | 0.8, 1.8 | 1.6, 2.8 |
| range | 14 | 16 |
| damage | 14 | 18 |
| cooldown | 1.3 s | 1.4 s |
| fireball | 10 units/s | 9 units/s |
| points | 500 | 5000 |

Most of that is one row in a table. He walks, sees and warns with the same code as a grunt. Two rules belong only to him.

**He gets angry.** Down to half his health he throws one fireball. From 450 on he throws three, a fan with 0.25 radians between them, about 14 degrees. At a distance of 8 units the outer two pass 8 * tan(0.25) = 2 units to your left and right. In the first phase you step aside. In the second phase, stepping aside brings you into the next ball. You have to step between them, or behind a pillar.

**He locks the exit.** The exit line asks whether a boss lives. If so, it answers with a message and nothing else happens.

How much does he take? With 90 damage a rocket needs 900 / 90 = 10 direct hits, and the armory holds 14 rockets. The shotgun does it in 15 perfect shots, the chaingun in 82, the pistol in 75. Bring rockets.

## A locked door is a promise

"The exit opens when the boss is dead" is really two promises: it stays closed before, and it opens after. A test has to try both. It also has to try both ways of leaving, because an exit works by using it and by walking through:

1. Stand in front of the exit while the Warden lives. Use it. The level goes on, and the message is `The Warden still stands`.
2. Walk through the line. The level goes on.
3. Remove his health. Walk back over the line. Now the level is done.

The third step contains a small surprise. A player who already stands behind the line when the boss dies has to cross it once more. That happens only if you waited in the exit, so we left it as it is.

## The code

Only the program changes. The Warden was already in the table of `0xC0` and in `enemy.c` of `0xC4`, but no map had placed him.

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
#include <math.h>
#include <stddef.h>

// Window size at the start.
#define WIDTH 1280
#define HEIGHT 720
// Most steps in one frame, so a long pause does not freeze the game.
#define MAX_TICKS 5
// Levels so far. The game starts with the last one.
#define LEVELS CAMPAIGN_COUNT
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

This is the part of `enemy.c` that makes him angry, for a second look:

```c
static void throw_shots(sim_t *s, const ent_t *e) {
  throw_one(s, e, 0.0f);
  if (e->kind != K_BOSS || e->hp > KINDS[K_BOSS].hp / 2.0f)
    return;
  throw_one(s, e, FAN_ANGLE), throw_one(s, e, -FAN_ANGLE);
}
```

And this is the lock in `lines.c`:

```c
static void leave(sim_t *s) {
  if (boss_alive(s))
    deny(s, "The Warden still stands");
  else
    s->status = SIM_DONE;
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

New in `assets/maps` is `level6.json`. The test is in `tests/level_six_test.c`.

## Build and run

```sh
cd lessons/0xC6-level-six
make run
```

Take everything in the armory before you open the door. The bar at the top appears when the Warden has noticed you. It turns from orange to red when he gets angry. If you want to see the fight first, press `B`.

## Line by line

### The two boss rules

- `throw_shots` throws the first fireball in any case. The next line sends everybody home who is not a boss, and the boss too while he has more than 450 health. At exactly 450 he is angry.
- `leave` and `boss_alive` go through all entities and look for a living `K_BOSS`. No level number appears in the code. If you put a boss into level two, its exit locks as well.

### `game.c`: new in this lesson

- `LEVELS` is `CAMPAIGN_COUNT` now, 6. The program starts with the last level.
- `awake_boss` returns the boss when he has noticed you and lives. Otherwise it returns `NULL`.
- `draw_boss` draws nothing for `NULL`. Otherwise it draws a dark bar over half of the window, 1280 * 0.5 = 640 pixels, and a bright one on top. With 675 health the part is 675 / 900 = 0.75, which gives 480 pixels.

### `game.c`: as before

- `enter_level`, `step`, `update` and `game_run` run the level. The bot still thinks along while you play.
- `axis`, `read_weapon`, `collect_hands` and `collect_input` read the hands of the player. `read_skill` and `read_keys` read the keys for the program.
- `draw_center`, `draw_counts`, `draw_head`, `draw_result` and `draw` paint, `load_files` and `start` prepare everything.

## Under the hood

- **A boss without a boss file.** One table row and two short rules. New code has new mistakes, and the shared enemy code has already been tested in `0xC4` and `0xC5`.
- **The bar reads, it does not store.** It asks the entity in every frame. There is no second number that could be wrong.
- **Why the bar waits.** A bar in the armory would tell you that he is there and where the fight begins. It appears when he turns to you.
- **The pillars were measured.** They are two cells thick, wide enough to hide a body of 0.6 completely, and four cells or more from every wall, so that nobody gets trapped behind them.

## Testing

`make test` runs `tests/level_six_test.c`:

- the Warden has 900 health, sleeps at the start and is worth 5000 points
- while he lives the exit refuses, by use and by walking, and says why
- after his death the exit works
- above half his health he throws one fireball, from 450 down three
- a pillar between you and him blocks his view
- the armory holds 14 rockets, and ten hits are enough
- the bot beats him on all three difficulties, starting with a pistol

```
skill 0: 47.6 s, health 100, rockets left 8
skill 1: 45.6 s, health 100, rockets left 8
skill 2: 47.9 s, health 92, rockets left 8
level six: all tests passed
```

For a check we took the question `boss_alive` out of `leave`. `test_exit_denied` fails: the level is over, and the Warden has not even looked up.

## Common mistakes

- **Only more health.** A boss with one attack and a thousand health is a long grunt. Give the fight a second phase.
- **No ammunition in the level.** The player arrives empty and cannot win. Count what the room gives.
- **Testing only that the exit opens.** It might have been open all the time.
- **Checking the level number.** `if (level == 5)` breaks when somebody adds a level.

## Checkpoint

- The bar appears when the Warden sees you and turns red at half.
- You can walk to the exit while he lives, and it does not open.
- `make test` prints three wins.

## Exercises

1. On hard, how much health does one fireball of the Warden cost without armor?
2. How far apart are the balls of the fan at 4 units?
3. Give him a third phase below 200 health with five fireballs. Which function changes?
4. Put a second boss into the arena. When does the exit open?

## Answers

1. 18 * 1.5 = 27. Four hits are deadly.
2. 4 * tan(0.25) = 1.02 units. You are 0.6 wide, so you fit between them, with little room to spare.
3. `throw_shots`. After the two extra balls, return if `hp` is above 200, and throw two more with twice the angle.
4. When both are dead. `boss_alive` looks for any living boss.

## What you learned

- A boss can be a table row plus one or two rules.
- An arena is built from distance, cover and supplies.
- A room before the fight prepares the player without a word.
- A lock needs two tests: closed before, open after.

## Next

[Lesson 0xC7 - Campaign Flow](chapter-0xC7-campaign-flow.md): six levels become one game, and your weapons come along.
