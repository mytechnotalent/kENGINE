# Lesson 0xE5 - Optimization

> **Before you start:** [Lesson 0xE4 - Profiling](chapter-0xE4-profiling.md)
>
> **Goal:** the profile says: drawing the walls takes most of the processor time, and we send the same walls again in every frame. We keep them in the memory of the graphics card instead, make the drawing about three times faster, and compare more than a thousand pictures pixel by pixel to be sure that nothing else changed. By the end you will be able to optimize without fear, and to throw away a faster version that is not right.
>
> **Files:** [`lessons/0xE5-optimization/`](../lessons/0xE5-optimization/)

Controls: `Up`, `Down`, `Enter` and `Escape` in menus, `Left` and `Right` for options. In a level `W` `A` `S` `D` walk, the mouse or the arrow keys look, left mouse button or left `Ctrl` fires, `E` opens doors, `1` to `4` choose a weapon, `Escape` pauses. `F3` shows and hides the measurements.

## What you need

- Lesson `0xE4` (profiling) finished
- `clang-format` for the format check

## New words

| Word | Meaning |
| --- | --- |
| optimize | to make faster without changing the result |
| triangle | three corners; the graphics card builds everything from them |
| mesh | a set of triangles that belong together |
| immediate drawing | sending every corner again in every frame |
| cached | kept for the next time instead of made again |
| stale | kept too long: the original has changed |
| shader | a small program that runs on the graphics card |
| reference | a version we trust and compare with |

## What we do too often

Until now `world_draw` did three jobs for every cell in every frame:

1. **collect:** which floors, ceilings and wall pieces can be seen, and where are their corners?
2. **light:** how far is each corner from the eye, and how dark does that make it?
3. **send:** hand every corner to the graphics card.

The Archive has 5608 triangles, that is 16,824 corners. At 60 pictures per second we described a million corners per second, and nearly all of them were the same as before.

Which of the jobs have to be done again?

| Job | Changes when |
| --- | --- |
| collect | a door or lift moves, or another level begins |
| light | the player moves |
| send places | the same as "collect" |
| send light | the same as "light" |

So the triangles may stay on the graphics card. Only the light, four bytes per corner, has to follow the player.

## When is the copy stale?

Every cache has the same danger: the original changes and nobody tells the copy. A door would open, and you would still see it closed.

We could call "please renew" wherever something moves. One forgotten place would be enough for a wrong picture. Instead `world_draw` checks by itself. It remembers the level from which the triangles were made, and compares it with the current one in every frame: all heights and the whole map. That is 78 KB, needs about 0.002 ms, and cannot be forgotten.

While a door moves, the triangles are collected again in every frame. That costs more, but only for about a second.

## Is the picture the same?

"Looks the same" is not a test. `tools/compare.c` keeps the old drawing from `0xE4` as a reference in `tools/oldwalls.c`. The bot plays all six levels. Every 20 frames both versions draw the same view, and the tool compares all 921,600 pixels.

The machine is a Mac Studio with an Apple M2 Max, 12 processor cores and 32 GB of memory, macOS 27.3.1, raylib 6.2, on December 26, 2026. Times are processor time per frame in milliseconds:

```text
level        triangles   old way   slow     new way   slow
The Gatehouse    1964     0.0891 0.0930     0.0387 0.0600
The Cisterns     3052     0.1242 0.1290     0.0454 0.0810
The Foundry      3488     0.1369 0.1450     0.0499 0.0890
The Archive      5608     0.2108 0.2170     0.0670 0.1340
The Pit          4816     0.1839 0.1910     0.0611 0.1230
The Warden       3104     0.1288 0.1330     0.0463 0.0860
1153 pictures compared, 0 pixels differ
```

**Not a single pixel differs in 1153 pictures.** The Archive went from 0.2108 to 0.0670 ms, about three times faster. The slow column shows the frames in which something moves: 0.1340, still faster than the old way.

The profile from the last lesson, now with the new drawing:

```text
zone        calls      total        own   share
step         5412     0.0030     0.0002    0.3%
doors        5412     0.0005     0.0005    0.6%
player       5412     0.0002     0.0002    0.2%
items        5412     0.0004     0.0004    0.5%
weapons      5412     0.0001     0.0001    0.1%
enemies      5412     0.0014     0.0014    1.6%
shots        5412     0.0002     0.0002    0.2%
walls        5412     0.0636     0.0636   73.7%
sprites      5412     0.0197     0.0197   22.8%
```

"walls" fell from 0.2086 to 0.0636. The sprites fell too, from 0.0763 to 0.0197, although we did not touch them. I did not expect that, and I do not know the exact reason. Probably the graphics driver has less to clean up before the sprites when the walls do not go through the same list. A profile is good for such surprises.

And the whole frame, processor and graphics card one after the other? In `make measure` the slow frame of The Archive went from 0.61 to 0.48 ms. That is a smaller gain, because the graphics card still paints the same number of pixels. Amdahl again.

## The faster version I threw away

There was an even faster one. The graphics card can calculate the light itself, in a shader. Then nothing has to be sent at all, and the walls of The Archive took about 0.025 ms.

The comparison said no. In the first version many pictures had a few pixels that were one step of 255 brighter or darker. The shader divided by 255 and rounded a little differently. I repaired that with a table, and the next comparison found one last picture, in level 6. There one corner stood exactly on the border between two steps of brightness. The square root of the shader fell on one side, the one of C on the other. 24 pixels differed by one step.

No player would ever see it. But the rule was "the same picture", and I had set it before I saw the result. Rules that bend afterwards are worth nothing. With "almost the same" we would also lose our best test: 0 is easy to check, "only a few" has to be discussed every time. The version in this folder uses the same C function for the light as before, so the result is the same by construction. The shader version is not in the folder; exercise 4 invites you to write it.

## The code

```text
src/
  shape.h, shape.c        <- new: collects the triangles, calculates the light
  world.h, world.c        <- changed: keeps the triangles on the graphics card
tools/
  oldwalls.h, oldwalls.c  <- new: the drawing of 0xE4 as a reference
  compare.c               <- new: compares speed and pixels
tests/
  shape_test.c            <- new
Makefile                  <- changed: one more helper and one more tool
```

`tools/oldwalls.c` is not printed here. It is `world.c` from `0xE4` with other names: `old_load` and `old_draw` instead of `world_load` and `world_draw`.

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
| `game.c` | the game loop | `0xCE`, this block |
| `stopwatch.h`, `stopwatch.c` | milliseconds on a steady clock | `0xE0` |
| `frametime.h`, `frametime.c` | average, slow and worst time | `0xE0` |
| `panel.h`, `panel.c` | lines of text over the picture | `0xE0` |
| `meter.h`, `meter.c` | measures the running game, `F3` | `0xE0`, grows until `0xE6` |
| `memuse.h`, `memuse.c` | most memory in use | `0xE1` |
| `laps.h`, `laps.c` | times of one job after the other | `0xE2` |
| `budget.h`, `budget.c` | the parts of a frame | `0xE3` |
| `prof.h`, `prof.c` | named zones that measure | `0xE4` |

```c
// src/shape.h
#ifndef SHAPE_H
#define SHAPE_H

#include "level.h"

/**
 * @brief Corners of triangles, three after each other make one triangle
 */
typedef struct {
  Vector3 *pos; // Places, y is height.
  Vector2 *uv;  // Places in the tile picture, 0 to 1.
  float *light; // Brightness before distance, 0 to 1.
  Color *color; // Brightness at the distance of the viewer.
  int count;    // Corners stored.
  int capacity; // Corners that fit.
} shape_t;

/**
 * @brief Collect every visible surface at its current height
 *
 * @param s shape, all zero before the first call, its memory is used again
 * @param l level
 * @return false when there is not enough memory
 */
bool shape_build(shape_t *s, const level_t *l);

/**
 * @brief Compute the light of every corner for a viewer
 *
 * @param s shape
 * @param eye viewer, far corners become darker
 * @return none
 */
void shape_light(shape_t *s, Vector3 eye);

/**
 * @brief Free the memory
 *
 * @param s shape, empty after this
 * @return none
 */
void shape_free(shape_t *s);

#endif // SHAPE_H
```

```c
// src/shape.c
#include "shape.h"
#include "raymath.h"
#include "world.h"
#include <math.h>
#include <stdlib.h>

// Tiles per row and column of the picture.
#define TILES 4
// Half a texel of the 512 pixel picture, keeps neighbors from bleeding in.
#define INSET (0.5f / 512.0f)

/**
 * @brief One corner of a piece
 */
typedef struct {
  Vector3 pos; // Place, y is height.
  Vector2 uv;  // Place in the tile picture.
  float light; // Brightness before distance.
} corner_t;

// Neighbor steps, and the two corners of the cell side they cross.
static const int DIRS[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
static const int SIDES[4][4] = {
    {1, 0, 1, 1}, {0, 1, 0, 0}, {1, 1, 0, 1}, {0, 0, 1, 0}};
// Brightness of the four wall directions, so that corners stand out.
static const float FACING[4] = {0.8f, 0.8f, 1.0f, 1.0f};
// Corners of a wall piece: left or right end, bottom or top.
static const int AT[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
// Corners of a piece in the order of its two triangles.
static const int SPLIT[6] = {0, 1, 2, 0, 2, 3};
// The piece that is being collected.
static corner_t quad[4];
// The shape that is being built.
static shape_t *out;

/**
 * @brief Store one corner of a triangle, or only count it when it does not fit
 *
 * @param c corner
 * @return none
 */
static void store(const corner_t *c) {
  if (out->count < out->capacity) {
    out->pos[out->count] = c->pos, out->uv[out->count] = c->uv;
    out->light[out->count] = c->light;
  }
  ++out->count;
}

/**
 * @brief Collect one corner of a piece, the last one stores both triangles
 *
 * @param i corner of the piece, 0 to 3
 * @param p position
 * @param tile tile number from 1
 * @param at place inside the tile, 0 to 1
 * @param light brightness before distance
 * @return none
 */
static void corner(int i, Vector3 p, int tile, Vector2 at, float light) {
  float size = 1.0f / TILES - 2.0f * INSET;
  float u = (float)((tile - 1) % TILES) / TILES + INSET + at.x * size;
  float v = (float)((tile - 1) / TILES) / TILES + INSET + at.y * size;
  quad[i] = (corner_t){p, {u, v}, light};
  for (int k = 0; k < 6 && i == 3; ++k)
    store(&quad[SPLIT[k]]);
}

/**
 * @brief Collect the floor or ceiling of one cell
 *
 * @param x column
 * @param y row
 * @param h height
 * @param tile tile number
 * @param up true for floors, false for ceilings
 * @return none
 */
static void flat(int x, int y, float h, int tile, bool up) {
  static const int ORDER[2][4] = {{0, 1, 2, 3}, {0, 3, 2, 1}};
  for (int i = 0; i < 4; ++i) {
    const int *at = AT[ORDER[up][i]];
    Vector2 a = {(float)at[0], (float)at[1]};
    corner(i, (Vector3){(float)x + a.x, h, (float)y + a.y}, tile, a, 0.9f);
  }
}

/**
 * @brief Collect one wall piece, at most one unit tall
 *
 * @param x column
 * @param y row
 * @param d direction the piece blocks
 * @param span bottom and top
 * @param tile tile number
 * @return none
 */
static void piece(int x, int y, int d, Vector2 span, int tile) {
  for (int i = 0; i < 4; ++i) {
    const int *side = &SIDES[d][AT[i][0] * 2];
    float h = AT[i][1] ? span.y : span.x;
    Vector2 at = {(float)AT[i][0], 1.0f - h + span.x};
    corner(i, (Vector3){x + side[0], h, y + side[1]}, tile, at, FACING[d]);
  }
}

/**
 * @brief Collect a wall span as a stack of pieces
 *
 * @param x column
 * @param y row
 * @param d direction
 * @param s bottom and top, nothing is stored when they are the wrong way round
 * @param tile tile number
 * @return none
 */
static void stack(int x, int y, int d, Vector2 s, int tile) {
  for (float h = s.x; h < s.y; h += 1.0f)
    piece(x, y, d, (Vector2){h, fminf(h + 1.0f, s.y)}, tile);
}

/**
 * @brief Wall tile of a cell, from the walls layer
 *
 * @param l level
 * @param x column
 * @param y row
 * @return tile number, 1 outside the map
 */
static int wall_tile(const level_t *l, int x, int y) {
  if (x < 0 || y < 0 || x >= l->map.width || y >= l->map.height)
    return 1;
  return l->map.walls[y * l->map.width + x];
}

/**
 * @brief Part of a span that can be seen from a sector
 *
 * @param s span
 * @param here sector of the viewer's side
 * @return bottom and top, the wrong way round when nothing is visible
 */
static Vector2 clip(span_t s, sector_t here) {
  return (Vector2){fmaxf(s.bottom, here.floor), fminf(s.top, here.ceil)};
}

/**
 * @brief Collect one side of a cell
 *
 * A floor that is higher here than next door belongs to the lower cell, so
 * each step is stored once, by the cell that sees it.
 *
 * @param l level
 * @param x column
 * @param y row
 * @param d direction
 * @return none
 */
static void side(const level_t *l, int x, int y, int d) {
  sectormap_t v = level_view(l);
  sector_t here = l->live[sector_id(&v, x, y)];
  int dx = DIRS[d][0], dy = DIRS[d][1], tile = wall_tile(l, x + dx, y + dy);
  span_t low = sector_lower(&v, x, y, dx, dy);
  span_t high = sector_upper(&v, x, y, dx, dy);
  stack(x, y, d, clip(low, here), tile), stack(x, y, d, clip(high, here), tile);
}

/**
 * @brief Collect the floor and the ceiling of one open cell
 *
 * @param l level
 * @param i cell index
 * @return none
 */
static void flats(const level_t *l, int i) {
  int x = i % l->map.width, y = i / l->map.width;
  sector_t s = l->live[l->map.cells[i]];
  if (l->map.cells[i] == 0 || s.ceil <= s.floor)
    return;
  flat(x, y, s.floor, l->map.floors[i], true);
  flat(x, y, s.ceil, l->map.ceilings[i], false);
}

/**
 * @brief Collect one cell with its four sides
 *
 * @param l level
 * @param i cell index
 * @return none
 */
static void cell(const level_t *l, int i) {
  if (l->map.cells[i] == 0)
    return;
  flats(l, i);
  for (int d = 0; d < 4; ++d)
    side(l, i % l->map.width, i / l->map.width, d);
}

/**
 * @brief Go through all cells and store what fits
 *
 * @param s shape
 * @param l level
 * @return none
 */
static void walk(shape_t *s, const level_t *l) {
  s->count = 0, out = s;
  for (int i = 0; i < l->map.width * l->map.height; ++i)
    cell(l, i);
}

/**
 * @brief Get memory for a number of corners
 *
 * @param s empty shape
 * @param n corners
 * @return false when there is not enough memory
 */
static bool reserve(shape_t *s, int n) {
  size_t count = (size_t)n;
  s->pos = malloc(count * sizeof(*s->pos));
  s->uv = malloc(count * sizeof(*s->uv));
  s->light = malloc(count * sizeof(*s->light));
  s->color = malloc(count * sizeof(*s->color)), s->capacity = n;
  return s->pos && s->uv && s->light && s->color;
}

bool shape_build(shape_t *s, const level_t *l) {
  walk(s, l);
  int n = s->count;
  if (n <= s->capacity)
    return true;
  shape_free(s);
  return reserve(s, n) ? walk(s, l), true : (shape_free(s), false);
}

void shape_light(shape_t *s, Vector3 eye) {
  for (int i = 0; i < s->count; ++i) {
    float d = Vector3Distance(s->pos[i], eye);
    unsigned char c = (unsigned char)(255.0f * s->light[i] * world_light(d));
    s->color[i] = (Color){c, c, c, 255};
  }
}

void shape_free(shape_t *s) {
  free(s->pos), free(s->uv), free(s->light), free(s->color);
  *s = (shape_t){0};
}
```

```c
// src/world.h
#ifndef WORLD_H
#define WORLD_H

#include "level.h"

/**
 * @brief Load the tile picture
 *
 * @param none
 * @return true on success
 */
bool world_load(void);

/**
 * @brief Free the tile picture
 *
 * @param none
 * @return none
 */
void world_unload(void);

/**
 * @brief Draw every floor, ceiling and wall at its current height
 *
 * Call it between BeginMode3D and EndMode3D. The triangles stay in the memory
 * of the graphics card until a height changes or another level comes.
 *
 * @param l level
 * @param eye viewer, far surfaces are drawn darker
 * @return none
 */
void world_draw(const level_t *l, Vector3 eye);

/**
 * @brief Corners of the triangles that the graphics card keeps
 *
 * @param none
 * @return count
 */
int world_corners(void);

/**
 * @brief Brightness of a surface at a distance
 *
 * @param d distance in units
 * @return 0.12 far away to 1 at the eye
 */
float world_light(float d);

#endif // WORLD_H
```

```c
// src/world.c
#include "world.h"
#include "raymath.h"
#include "shape.h"
#include <string.h>

// Distance at which light has faded.
#define FADE 20.0f
// Smallest brightness.
#define DARKEST 0.12f
// Place of the colors among the buffers of a mesh.
#define COLORS 3

// Tile picture, drawn with the normal shader of raylib.
static Material material;
// Triangles of the level, and the level they were made from.
static shape_t shape;
static level_t drawn;
// The same triangles in the memory of the graphics card.
static Mesh mesh;

bool world_load(void) {
  Texture2D tiles = LoadTexture("assets/tiles.png");
  SetTextureFilter(tiles, TEXTURE_FILTER_POINT);
  material = LoadMaterialDefault();
  SetMaterialTexture(&material, MATERIAL_MAP_DIFFUSE, tiles);
  return tiles.id != 0;
}

/**
 * @brief Free the triangles on the graphics card
 *
 * The arrays belong to shape, so UnloadMesh must not free them.
 *
 * @param none
 * @return none
 */
static void unload_mesh(void) {
  mesh.vertices = mesh.texcoords = NULL, mesh.colors = NULL;
  if (mesh.vboId != NULL)
    UnloadMesh(mesh);
  mesh = (Mesh){0};
}

void world_unload(void) {
  unload_mesh(), shape_free(&shape);
  UnloadMaterial(material);
}

float world_light(float d) { return Clamp(1.0f - d / FADE, DARKEST, 1.0f); }

int world_corners(void) { return shape.count; }

/**
 * @brief Copy the triangles to the graphics card
 *
 * @param none
 * @return none
 */
static void send_mesh(void) {
  unload_mesh();
  mesh.vertexCount = shape.count, mesh.triangleCount = shape.count / 3;
  mesh.vertices = (float *)shape.pos, mesh.texcoords = (float *)shape.uv;
  mesh.colors = (unsigned char *)shape.color;
  UploadMesh(&mesh, true);
}

/**
 * @brief Whether the triangles fit the level as it is now
 *
 * @param l level
 * @return false after another level was loaded and while something moves
 */
static bool current(const level_t *l) {
  return memcmp(drawn.live, l->live, sizeof(l->live)) == 0 &&
         memcmp(&drawn.map, &l->map, sizeof(l->map)) == 0;
}

/**
 * @brief Collect all triangles of a level that has changed and send them
 *
 * @param l level
 * @param eye viewer
 * @return none
 */
static void renew(const level_t *l, Vector3 eye) {
  memcpy(&drawn, l, sizeof(drawn)), shape_build(&shape, l);
  shape_light(&shape, eye);
  shape.count > 0 ? send_mesh() : unload_mesh();
}

/**
 * @brief Send only the light, for a level that has not changed
 *
 * @param eye viewer
 * @return none
 */
static void relight(Vector3 eye) {
  shape_light(&shape, eye);
  int size = shape.count * (int)sizeof(Color);
  if (size > 0)
    UpdateMeshBuffer(mesh, COLORS, shape.color, size, 0);
}

void world_draw(const level_t *l, Vector3 eye) {
  current(l) ? relight(eye) : renew(l, eye);
  if (shape.count > 0)
    DrawMesh(mesh, material, MatrixIdentity());
}
```

```c
// tools/oldwalls.h
#ifndef OLDWALLS_H
#define OLDWALLS_H

#include "level.h"

/**
 * @brief Load the tile picture for the old drawing
 *
 * @param none
 * @return true on success
 */
bool old_load(void);

/**
 * @brief Draw a level as lesson 0xE4 did, sending every corner every time
 *
 * @param l level
 * @param eye viewer
 * @return none
 */
void old_draw(const level_t *l, Vector3 eye);

#endif // OLDWALLS_H
```

```c
// tools/compare.c
#include "campaign.h"
#include "canvas.h"
#include "frametime.h"
#include "oldwalls.h"
#include "replay.h"
#include "rlgl.h"
#include "stopwatch.h"
#include "view.h"
#include "world.h"
#include <stdio.h>
#include <string.h>

// Every how many frames the pictures are compared.
#define EVERY 20
// View angle of the game in degrees.
#define ANGLE 75.0f
// Ways to draw.
#define WAYS 2

// Milliseconds per way and frame.
static float ms[WAYS][REPLAY_MAX];
// Pictures compared, and pixels that differ.
static int compared, wrong;

// The old way and the new way.
static void (*const DRAW[WAYS])(const level_t *, Vector3) = {old_draw,
                                                             world_draw};

/**
 * @brief Draw the walls in one way
 *
 * @param way number of the way
 * @return milliseconds of the processor, without the graphics card
 */
static float draw(int way) {
  const sim_t *s = replay_sim();
  Camera3D c = view_camera(s, sim_eye(s), 1.0f, ANGLE);
  double start = (canvas_begin(c), watch_ms());
  DRAW[way](&s->level, c.position), rlDrawRenderBatchActive();
  start = watch_ms() - start;
  return canvas_end(), canvas_wait(), (float)start;
}

/**
 * @brief Count the pixels that differ
 *
 * @param a first picture
 * @param b second picture of the same size
 * @return number of pixels
 */
static int differ(Image a, Image b) {
  const Color *x = a.data, *y = b.data;
  int n = 0;
  for (int i = 0; i < a.width * a.height; ++i)
    n += memcmp(&x[i], &y[i], sizeof(Color)) != 0;
  return n;
}

/**
 * @brief Draw the old and the new way and compare the pictures
 *
 * @param none
 * @return none
 */
static void check(void) {
  draw(0);
  Image a = canvas_copy();
  draw(WAYS - 1);
  Image b = canvas_copy();
  wrong += differ(a, b), ++compared;
  UnloadImage(a), UnloadImage(b);
}

/**
 * @brief Play one step and draw it in all ways
 *
 * @param n frame number
 * @param c command of the bot
 * @return none
 */
static void frame(int n, const cmd_t *c) {
  sim_tick(replay_sim(), c);
  for (int i = 0; i < WAYS; ++i)
    ms[i][n] = draw(i);
  if (n % EVERY == 0)
    check();
}

/**
 * @brief Let the bot play a level
 *
 * @param level number in the campaign
 * @return number of frames
 */
static int play(int level) {
  int n = 0;
  cmd_t c;
  for (bool ok = replay_load(level); ok && replay_think(&c); ++n)
    frame(n, &c);
  return n;
}

/**
 * @brief Compare one level and print average and slow time of every way
 *
 * @param level number in the campaign
 * @return none
 */
static void measure(int level) {
  int n = play(level);
  printf("%-14s %6d ", CAMPAIGN[level].name, world_corners() / 3);
  for (int i = 0; i < WAYS; ++i) {
    pace_t p = pace_of(ms[i], n);
    printf("  %8.4f %6.4f%s", p.average, p.slow, i < WAYS - 1 ? " " : "\n");
  }
}

/**
 * @brief Compare all levels
 *
 * @param none
 * @return 0 when every picture is the same
 */
int main(void) {
  bool ok = canvas_open() && world_load() && old_load();
  puts("level        triangles   old way   slow     new way   slow");
  for (int i = 0; i < CAMPAIGN_COUNT && ok; ++i)
    measure(i);
  printf("%d pictures compared, %d pixels differ\n", compared, wrong);
  return !ok || wrong > 0;
}
```

```c
// tests/shape_test.c
#include "campaign.h"
#include "shape.h"
#include "world.h"
#include "raymath.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// A level made by hand, and one from the campaign.
static level_t room, big;
// Shape under test.
static shape_t shape;

/**
 * @brief Make a map of 4 by 3 cells with two open cells side by side
 *
 * @param none
 * @return none
 */
static void make_room(void) {
  memset(&room, 0, sizeof(room));
  room.map.width = 4, room.map.height = 3, room.map.def_count = 3;
  room.map.cells[5] = 1, room.map.cells[6] = 2;
  for (int i = 0; i < 12; ++i)
    room.map.walls[i] = room.map.floors[i] = room.map.ceilings[i] = 1 + i % 3;
}

/**
 * @brief Collect the triangles of the room
 *
 * @param left floor and ceiling of the left cell
 * @param right floor and ceiling of the right cell
 * @return number of pieces, two triangles each
 */
static int pieces(sector_t left, sector_t right) {
  make_room();
  room.live[1] = left, room.live[2] = right;
  assert(shape_build(&shape, &room) && shape.count % 6 == 0);
  return shape.count / 6;
}

/**
 * @brief Count the pieces of small rooms by hand
 *
 * @param none
 * @return none
 */
static void test_count(void) {
  sector_t open = {0, 2}, step = {0.5f, 2}, shut = {0, 0};
  assert(pieces(open, open) == 4 + 6 * 2);
  assert(pieces(open, step) == 4 + 6 * 2 + 1);
  assert(pieces(open, shut) == 2 + 3 * 2 + 2);
  assert(pieces(shut, shut) == 0);
}

/**
 * @brief Whether a triangle turns its front to a point
 *
 * @param p its three corners
 * @param to point
 * @return true when the point sees the front
 */
static bool faces(const Vector3 *p, Vector3 to) {
  Vector3 a = Vector3Subtract(p[1], p[0]), b = Vector3Subtract(p[2], p[0]);
  Vector3 way = Vector3Subtract(to, p[0]);
  return Vector3DotProduct(Vector3CrossProduct(a, b), way) > 0.0f;
}

/**
 * @brief Every triangle turns its front to the inside of the room
 *
 * The graphics card does not draw the back of a triangle.
 *
 * @param none
 * @return none
 */
static void test_front(void) {
  pieces((sector_t){0, 2}, (sector_t){0, 2});
  Vector3 inside = {2.0f, 1.0f, 1.5f};
  for (const Vector3 *p = shape.pos; p < shape.pos + shape.count; p += 3)
    assert(faces(p, inside));
}

/**
 * @brief Light and picture places stay in their limits
 *
 * @param s shape
 * @return none
 */
static void check_values(const shape_t *s) {
  for (int i = 0; i < s->count; ++i) {
    assert(s->uv[i].x > 0.0f && s->uv[i].x < 1.0f);
    assert(s->uv[i].y > 0.0f && s->uv[i].y < 1.0f);
    assert(s->light[i] >= 0.8f && s->light[i] <= 1.0f);
  }
}

/**
 * @brief Collect the triangles of one level twice
 *
 * @param s level of the campaign
 * @return none
 */
static void check_level(const stage_t *s) {
  assert(level_load(&big, s->file) && shape_build(&shape, &big));
  int count = shape.count;
  printf("%-14s %5d triangles\n", s->name, count / 3);
  check_values(&shape);
  assert(shape_build(&shape, &big) && shape.count == count);
}

/**
 * @brief A corner is bright at the eye and dark far away
 *
 * @param none
 * @return none
 */
static void test_light(void) {
  pieces((sector_t){0, 2}, (sector_t){0, 2});
  Vector3 eye = shape.pos[0];
  float base = 255.0f * shape.light[0];
  shape_light(&shape, eye), assert(shape.color[0].r == (int)base);
  eye.x += 100.0f, shape_light(&shape, eye);
  assert(shape.color[0].r == (int)(base * 0.12f) && shape.color[0].a == 255);
}

/**
 * @brief Every level of the campaign, with memory that is used again
 *
 * @param none
 * @return none
 */
static void test_campaign(void) {
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    check_level(&CAMPAIGN[i]);
}

/**
 * @brief Freeing leaves an empty shape that can be used again
 *
 * @param none
 * @return none
 */
static void test_free(void) {
  shape_free(&shape);
  assert(shape.count == 0 && shape.capacity == 0 && shape.pos == NULL);
  assert(pieces((sector_t){0, 1}, (sector_t){0, 1}) == 4 + 6);
  shape_free(&shape), shape_free(&shape);
}

int main(void) {
  test_count(), test_front(), test_light(), test_campaign(), test_free();
  puts("shape: every test passed");
  return 0;
}
```

In the `Makefile` two lists grow:

```make
HELPERS := tools/canvas.c tools/replay.c tools/oldwalls.c
MEASURE := build/frames build/memory build/loadtime \
  build/shares build/profile build/compare
```

## Build and run

```sh
make run
make test
make measure
```

Play a level with doors and lifts and watch them closely. It has to look exactly like before. `make test` adds the size of each level:

```text
The Gatehouse   1956 triangles
The Cisterns    3048 triangles
The Foundry     3488 triangles
The Archive     5608 triangles
The Pit         4812 triangles
The Warden      3100 triangles
shape: every test passed
```

The table above has a few more triangles for some levels, because at the end of a level some doors stand open.

```sh
clang-format -i src/*.c src/*.h tests/*.c tools/*.c tools/*.h
```

## Line by line

### `store` and `corner` in `shape.c`

A piece of wall is a rectangle with four corners, but the graphics card wants triangles. `SPLIT` cuts it: corners 0, 1, 2 and corners 0, 2, 3. `corner` remembers the four corners in `quad`. With the last one it stores all six. `store` writes only when there is room, but it always counts.

### `flat`, `piece`, `stack`, `wall_tile`, `clip`, `side`, `flats` and `cell`

They moved here from `world.c`, and you know them from `0xC1`. A wall from height 0 to 2.5 is still a stack of three pieces: 0 to 1, 1 to 2, 2 to 2.5. The difference: they collect instead of drawing.

### `walk`, `reserve` and `shape_build`

`walk` goes through all cells. At the first call there is no room, so it only counts: 16,824 for The Archive. `reserve` asks for exactly that much memory, and a second walk stores everything. In the next call the memory is already there. If the system has no memory left, `shape_build` says `false` and leaves an empty shape.

### `shape_light`

The formula of the old `corner` function: 255 * base light * `world_light` of the distance. For a floor (0.9) at a distance of 10 units it is 255 * 0.9 * 0.5 = 114.75, stored as 114.

### `world_load` and `unload_mesh`

A material connects a picture with a shader; we take raylib's normal one. `unload_mesh` gives the memory on the graphics card back. It first removes our arrays from the mesh, because `UnloadMesh` would free them, and they belong to `shape`.

### `send_mesh`

It hands the arrays to a `Mesh` and uploads it. The casts tell C to see an array of `Vector3` as an array of numbers, three for each corner. The value `true` says: we will change this often.

### `current`

The staleness check. `memcmp` compares bytes and returns 0 when all are equal. It looks at the heights first, because they change more often.

### `renew`, `relight` and `world_draw`

When the level has changed, `renew` copies it, collects, lights and uploads. Otherwise `relight` calculates the light and sends only the colors: 16,824 * 4 bytes = 66 KB instead of all 394 KB. Then one call, `DrawMesh`, draws everything.

### `tools/compare.c`

`draw` draws the walls in one of the two ways and stops the time. `check` draws both and copies the pictures, `differ` counts pixels that are not equal. `frame` and `play` let the bot play, `measure` prints a row. The program returns a failure code if one pixel differs.

## Under the hood

- **What does it cost?** Memory. Each corner takes 28 bytes in our program and 24 on the graphics card. For The Archive that is 460 KB and 394 KB. Compared with 24 MB of pictures it is nothing.
- **Why did we not do this in `0xC1`?** Because the simple version was right, short and fast enough. It was easy to change and it is our reference today. A fast version without a reference cannot be checked.
- **Does it matter on this machine?** No. 0.14 ms less of 16.7 ms is invisible. On a computer ten times slower it is 1.4 ms per frame, and a laptop on battery has less work to do.
- **The checksums from `0xE0`** did not change either. `./build/frames` prints the same six numbers in both lessons.
- **Could we draw only what is in view?** Yes, that is culling from part III. The card already throws away what lies outside, and the profile does not ask for more.

## Testing

`tests/shape_test.c` opens no window. It checks with a tiny room of two cells:

- the number of pieces, counted by hand: 16 for two open cells, 17 with a step between them, none when both are shut
- every triangle turns its front to the inside, because the card does not draw backs
- the light is full at the eye and 12% far away
- all six levels: every value is in its limits, and collecting twice gives the same number
- freeing twice does no harm

I broke it twice. With the corners in the wrong order the second check failed. Then I removed the heights from `current`, so that doors were drawn stale. The unit test cannot see that, but `compare` did: 107,852,246 pixels were different.

## Common mistakes

- **Optimizing without a reference.** "I think it looks the same" is how strange errors begin.
- **Forgetting that a copy can be stale.** Ask of every cache: who notices a change?
- **Changing the rule after the result.** Decide first what "the same" means.
- **Testing an old program.** The `make` on my Mac compares times in whole seconds. My first broken version was edited in the same second as the last build, so it was never compiled, and the comparison happily said 0. After a suspicious result: `make clean`.
- **Going on after the goal.** We stop here, because the next gain would be invisible.

## Checkpoint

Before moving on, check that you can say yes to each line:

- You can say which of the three jobs still happens in every frame.
- Doors and lifts look right.
- `./build/compare` says that 0 pixels differ on your computer.
- You can explain why the faster shader version is not in the game.

## Exercises

1. A level has 2000 triangles. How many bytes of light do we send per frame?
2. The player stands still. Which work could we also save, and how would you notice that nothing moved?
3. Count how often `renew` is called in a level and show it in the panel.
4. Write the shader version. Change `compare.c` so that it also prints the largest difference of one color. Would you accept the result?

## Answers

1. 2000 * 3 * 4 = 24,000 bytes.
2. The light. Remember the last `eye` and skip `relight` when it is equal and the level is current.
3. A counter in `world.c`, a function that returns it, and one more line in `meter.c`.
4. The answer depends on the rule you set beforehand. If you choose "no color differs by more than 1", write it down, let the tool check it, and stay with it.

## What you learned

- Optimize the hot spot, and keep the old version as a reference.
- Do work again only when its input has changed.
- A cache needs somebody who notices changes, best of all the cache itself.
- Compare results exactly, and let a program do it.
- Faster but wrong is not an optimization.

## Next

[Lesson 0xE6 - Performance Milestone](chapter-0xE6-performance-milestone.md): we turn our measurements into limits that the game has to keep.
