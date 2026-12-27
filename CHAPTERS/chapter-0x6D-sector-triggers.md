# Lesson 0x6D - Sector Triggers

> **Before you start:** [Lesson 0x6C - Stairs and Steps](chapter-0x6C-stairs-and-steps.md)
>
> **Goal:** wire events to sector effects. A trigger table maps an event kind and a tag to action ids, honoring one-shot flags and a bounded action list. Tags group map areas, and the demo fires walk-over pads and a use switch that open and light tagged cells.
>
> **Files:** [`lessons/0x6D-sector-triggers/`](../lessons/0x6D-sector-triggers/)

Controls: `WASD` move, `E` use, `Esc` exits.

By the end you will be able to explain linedef triggers and tags, how a switch activates a group of sectors, one-shot versus repeatable triggers, and how scripts generalize the idea.

## What you need

- Lessons `0x6A` (doors) and `0x6C` (stairs) finished
- `clang-format` for the format check

## Triggers and tags

In DOOM a **linedef** carries a special number and a tag. When the player triggers the line - presses use on it, walks over it, shoots it - the engine runs the special on every **sector with that tag**: open the door, light the room, raise the stairs.

```
linedef special 103 (switch, open door, stay open), tag 3
   -> sector 12 (tag 3): ceiling rises
   -> sector 14 (tag 3): ceiling rises
```

DOOM's best known door is the exception. Special 1 is the door you open by pressing on it, and it ignores the tag: it opens the sector on the other side of that very line.

Two ideas:

- **Tags** group map regions. One line can affect many sectors; many lines can affect one group.
- **Triggers** decide *when*: walk-over pads fire automatically, switches need a press, shootable lines need a bullet.

The data:

```c
typedef struct {
  trigger_kind_t kind; // How it fires.
  int tag;             // Sector group it targets.
  int action;          // Action id.
  bool once;           // Fires once.
  bool fired;          // Already fired.
} trigger_t;
```

## Firing

```c
int triggers_fire(triggers_t *t, trigger_kind_t kind, int tag, int *actions,
                  int max) {
  int n = 0;
  for (int i = 0; i < t->count; ++i)
    if (n < max && fire_one(&t->list[i], kind, tag))
      actions[n++] = t->list[i].action;
  return n;
}
```

Every matching trigger contributes its action, up to the caller's capacity. `fire_one` is the policy:

```c
if (tr->kind != kind || tr->tag != tag || (tr->once && tr->fired))
  return false;
tr->fired = true;
return true;
```

- Kind and tag must match - a walk pad does not respond to use.
- A one-shot already fired is skipped.
- Firing marks `fired`, which is harmless for repeatable triggers (they ignore it) and decisive for one-shot ones.

The caller decides what an action *means* - in the demo, 0 opens and 1 lights.

## The demo

A tagged floor plan: cells carry tag 1, 2 or 3.

- Walking onto tag 1 fires a walk trigger that opens it (turns it green).
- Walking onto tag 2 fires a walk trigger that lights it (turns it yellow) - **once**, because its row is one-shot.
- Pressing `E` on tag 3 fires a use trigger that opens it.

Walk over tag 2, leave and return: it stays lit. Walk over tag 1 again: it fires again, though the cell looks the same because "open" is a boolean. The HUD counts every action since the start, so you can see it: entering tag 1 twice adds 2, entering tag 2 twice adds 1.

## New words

| Word | Meaning |
| --- | --- |
| trigger | an event that runs an action |
| linedef | DOOM's map edge with specials |
| tag | number grouping sectors |
| action | what a trigger does |
| one-shot | fires once |
| repeatable | fires every time |
| walk-over | trigger on entering |
| use | trigger on pressing a switch |
| shoot | trigger on a bullet |
| script | general-purpose sequence a trigger can start |

## The code

```
src/
  main.c      <- entry point
  game.c      <- tagged plan and firing
  game.h
  triggers.c  <- table and dispatch
  triggers.h
tests/
  triggers_test.c <- add, match, once, cap, enter
```

```c
// src/main.c
#include "game.h"

int main(void) { return game_run(); }
```

```c
// src/game.h
#ifndef GAME_H
#define GAME_H

// Window width in pixels.
#define SCREEN_W 800
// Window height in pixels.
#define SCREEN_H 450

/**
 * @brief Open the window, run the game loop and close it
 *
 * @param none
 * @return 0 on success
 */
int game_run(void);

#endif // GAME_H
```

```c
// src/triggers.h
#ifndef TRIGGERS_H
#define TRIGGERS_H

#include <stdbool.h>

// Maximum triggers.
#define TRIGGER_MAX 8

/**
 * @brief How a trigger fires
 */
typedef enum {
  TRIGGER_USE,   // Player presses a switch.
  TRIGGER_WALK,  // Player walks over the line.
  TRIGGER_SHOOT, // Player shoots it.
  TRIGGER_KINDS, // Number of kinds.
} trigger_kind_t;

/**
 * @brief One trigger line
 */
typedef struct {
  trigger_kind_t kind; // How it fires.
  int tag;             // Sector group it targets.
  int action;          // Action id, 0 opens and 1 lights in the demo.
  bool once;           // Fires once.
  bool fired;          // Already fired.
} trigger_t;

/**
 * @brief A table of triggers
 */
typedef struct {
  trigger_t list[TRIGGER_MAX]; // Triggers.
  int count;                   // Added.
} triggers_t;

/**
 * @brief Empty the table
 *
 * @param t triggers
 * @return none
 */
void triggers_init(triggers_t *t);

/**
 * @brief Add a trigger
 *
 * @param t triggers
 * @param tr trigger
 * @return false on invalid ids or a full table
 */
bool triggers_add(triggers_t *t, trigger_t tr);

/**
 * @brief Fire every matching trigger
 *
 * @param t triggers
 * @param kind what happened
 * @param tag tag of the place it happened
 * @param actions receives the action ids
 * @param max capacity of actions
 * @return number of actions written
 */
int triggers_fire(triggers_t *t, trigger_kind_t kind, int tag, int *actions,
                  int max);

/**
 * @brief Whether the player entered a tagged area since the last call
 *
 * @param last tag of the previous call, updated on every call
 * @param tag tag under the player now, 0 for none
 * @return true on the first call inside a new tag
 */
bool triggers_enter(int *last, int tag);

#endif // TRIGGERS_H
```

```c
// src/triggers.c
#include "triggers.h"

void triggers_init(triggers_t *t) { t->count = 0; }

bool triggers_add(triggers_t *t, trigger_t tr) {
  if (t->count >= TRIGGER_MAX || tr.tag < 0 || tr.action < 0)
    return false;
  t->list[t->count++] = tr;
  return true;
}

/**
 * @brief Whether one trigger matches and may fire
 *
 * @param tr trigger
 * @param kind event kind
 * @param tag event tag
 * @return true when it fires
 */
static bool fire_one(trigger_t *tr, trigger_kind_t kind, int tag) {
  if (tr->kind != kind || tr->tag != tag || (tr->once && tr->fired))
    return false;
  tr->fired = true;
  return true;
}

int triggers_fire(triggers_t *t, trigger_kind_t kind, int tag, int *actions,
                  int max) {
  int n = 0;
  for (int i = 0; i < t->count; ++i)
    if (n < max && fire_one(&t->list[i], kind, tag))
      actions[n++] = t->list[i].action;
  return n;
}

bool triggers_enter(int *last, int tag) {
  bool entered = tag != *last && tag != 0;
  *last = tag;
  return entered;
}
```

```c
// src/game.c
#include "game.h"
#include "triggers.h"
#include "raylib.h"
#include "raymath.h"

// Cell size in pixels.
#define CELLW 80
#define CELLH 56
// Grid size.
#define COLS 10
#define ROWS 8
// Player speed.
#define SPEED 320.0f
// Number of tags.
#define TAG_MAX 4

// Tag per cell, row-major.
static const int TAGS[ROWS][COLS] = {
    {0, 0, 1, 1, 0, 0, 2, 2, 0, 0}, {0, 0, 1, 1, 0, 0, 2, 2, 0, 0},
    {3, 3, 0, 0, 0, 0, 0, 0, 3, 3}, {3, 3, 0, 0, 0, 0, 0, 0, 3, 3},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
};
// The trigger table.
static triggers_t trig;
// Tag state.
static bool opened[TAG_MAX], lit[TAG_MAX];
// Last cell tag, to fire walk triggers on entry.
static int last_tag;
// Player position.
static Vector2 pos = {40, 40};
// Actions fired last.
static int actions[TRIGGER_MAX];
static int action_count;

/**
 * @brief Tag at a cell, 0 outside
 *
 * @param cx column
 * @param cy row
 * @return tag
 */
static int tag_at(int cx, int cy) {
  if (cx < 0 || cy < 0 || cx >= COLS || cy >= ROWS)
    return 0;
  return TAGS[cy][cx];
}

/**
 * @brief Apply one action to a tag
 *
 * @param tag tag
 * @param action action id
 * @return none
 */
static void apply(int tag, int action) {
  if (tag <= 0 || tag >= TAG_MAX)
    return;
  if (action == 0)
    opened[tag] = true;
  else
    lit[tag] = true;
}

/**
 * @brief Fire a trigger and apply its actions to the tag
 *
 * @param kind event kind
 * @param tag tag under the player
 * @return none
 */
static void fire(trigger_kind_t kind, int tag) {
  int n = triggers_fire(&trig, kind, tag, actions, TRIGGER_MAX);
  action_count += n;
  for (int i = 0; i < n; ++i)
    apply(tag, actions[i]);
}

/**
 * @brief Fire walk triggers when the player enters a tagged area
 *
 * @param tag tag under the player
 * @return none
 */
static void update_walk(int tag) {
  if (triggers_enter(&last_tag, tag))
    fire(TRIGGER_WALK, tag);
}

/**
 * @brief Move the player with WASD
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_player(float dt) {
  pos.x += ((float)IsKeyDown(KEY_D) - (float)IsKeyDown(KEY_A)) * SPEED * dt;
  pos.y += ((float)IsKeyDown(KEY_S) - (float)IsKeyDown(KEY_W)) * SPEED * dt;
  pos.x = Clamp(pos.x, 0, (float)SCREEN_W - 1);
  pos.y = Clamp(pos.y, 0, (float)SCREEN_H - 1);
}

/**
 * @brief One demo frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_player(GetFrameTime());
  int tag = tag_at((int)(pos.x / CELLW), (int)(pos.y / CELLH));
  update_walk(tag);
  if (IsKeyPressed(KEY_E))
    fire(TRIGGER_USE, tag);
}

/**
 * @brief Fill color for a cell tag
 *
 * @param tag tag, 0 for none
 * @return color
 */
static Color cell_color(int tag) {
  Color c = tag == 0 ? RAYWHITE : (Color){210, 210, 230, 255};
  if (tag > 0 && opened[tag])
    c = LIME;
  if (tag > 0 && lit[tag])
    c = (Color){255, 220, 120, 255};
  return c;
}

/**
 * @brief Draw one tagged cell
 *
 * @param x column
 * @param y row
 * @return none
 */
static void draw_cell(int x, int y) {
  int tag = TAGS[y][x];
  DrawRectangle(x * CELLW, y * CELLH, CELLW, CELLH, cell_color(tag));
  DrawText(TextFormat("%d", tag), x * CELLW + 34, y * CELLH + 18, 20,
           tag > 0 ? DARKGRAY : LIGHTGRAY);
}

/**
 * @brief Draw the whole grid
 *
 * @param none
 * @return none
 */
static void draw_map(void) {
  for (int y = 0; y < ROWS; ++y)
    for (int x = 0; x < COLS; ++x)
      draw_cell(x, y);
}

/**
 * @brief Draw the player dot
 *
 * @param none
 * @return none
 */
static void draw_player(void) { DrawCircleV(pos, 8.0f, MAROON); }

/**
 * @brief Draw the counters and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("actions: %d   triggers: %d", action_count, trig.count),
           10, SCREEN_H - 40, 16, DARKGRAY);
  DrawText("WASD move   E use   Esc quit", 10, SCREEN_H - 20, 16, GRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(RAYWHITE);
  draw_map();
  draw_player();
  draw_hud();
  EndDrawing();
}

/**
 * @brief Run the game loop until the window closes
 *
 * @param none
 * @return none
 */
static void loop(void) {
  while (!WindowShouldClose()) {
    update();
    draw();
  }
}

/**
 * @brief Set up the triggers and the frame cap
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  triggers_init(&trig);
  triggers_add(&trig, (trigger_t){TRIGGER_WALK, 1, 0, false, false});
  triggers_add(&trig, (trigger_t){TRIGGER_WALK, 2, 1, true, false});
  triggers_add(&trig, (trigger_t){TRIGGER_USE, 3, 0, false, false});
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x6D: Triggers");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x6D-sector-triggers
make run
```

Walk over the 1 and 2 cells, press `E` on a 3 cell.

## Line by line

### `trigger_t` and `triggers_t`

Kind, tag, action, and the two flags - five fields per rule, in a bounded table.

### `triggers_add`

Reject negative tag/action and a full table, then append.

### `fire_one`

The matching policy: right event, right tag, not a spent one-shot. Setting `fired` on every fire is what makes one-shots work and repeatables unaffected.

### `triggers_fire`

Scan, respect the output capacity, collect action ids, return how many. The caller applies them.

### `tag_at`

Cell tag from the grid, 0 outside.

### `apply`

Tag to state: action 0 opens, anything else lights. The mapping between action ids and effects lives here, the trigger table's consumer.

### `fire`

Dispatch, apply, and add the number of actions to the total in the HUD.

### `update_walk`

Fires when `triggers_enter` says the player came into a tagged area.

### `triggers_enter`

Compares the tag with the one from the previous frame, then stores the new one. Storing happens on **every** call, also for tag 0. Follow a player who walks onto tag 1, off it and back: the tags are 0, 1, 1, 0, 0, 1, and the answers are no, yes, no, no, no, yes. If tag 0 were not stored, the last value would still be 1 on the way back and the second visit would stay silent.

### `update_player`

Movement and clamping.

### `update`

Move, walk triggers, use key.

### `draw_cell`, `draw_map`, `draw_player`, `draw_hud`

Cells colored by tag state, the grid, the dot, the counters.

## Under the hood

- **DOOM's model.** Linedefs carry a special and a tag; the special's action applies to all sectors with the tag. Switches are linedefs with a texture change. Keys gate some specials.
- **Repeatable versus once.** Switches often toggle; walk-over lines may be once-only. DOOM encodes this in the special number.
- **Tags versus direct references.** Tags let one switch open two doors at once. Direct sector references are simpler but less flexible.
- **Action ids versus function pointers.** A table of `void (*)(int tag)` actions replaces the demo's `apply` and scales to many effects - the dispatcher pattern from `0x20`.
- **Scripts.** Hexen's ACS and DOOM 64's macros generalized triggers into code: a line runs a script, the script manipulates sectors, monsters and the player. Modern ports embed Lua or C.
- **Sequencing.** A trigger can start a chain (open, wait, close) - the mover state machine from `0x5A`.
- **Tags in the editor.** Tiled object properties (`0x65`) carry the tag and action, making the whole table data.

## Testing

`make test` runs `tests/triggers_test.c` against the real `triggers.c`:

- rows validate and a new table is empty
- only the matching kind and tag fire, and the right action is returned
- repeatable rows fire again while one-shot rows do not
- the action buffer capacity is respected
- entering an area fires once while the player stays, and again after leaving

The once test is the important one: it pins the `fired` flag's effect.

## Common Mistakes

- **Matching only the tag.** A walk pad fires on use.
- **Never clearing or setting `fired`.** One-shots repeat or repeatables stop.
- **No capacity check on actions.**
- **Firing walk triggers every frame.** Compare with the previous tag.
- **Applying actions to the wrong tag.** Use the event's tag.
- **Negative ids accepted.**
- **Assuming order of effects.** Multiple actions may interact.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `actions` goes up by 1 each time you enter a tag 1 area, and not while you stand in it.
- A tag 2 area counts only on the first visit.
- Tag 3 does nothing until you press `E`.
- `make test` passes.

## Exercises

1. Add keys that gate triggers.
2. Use function pointers for actions.
3. Add shoot triggers with the ray from `0x49`.
4. Load the trigger table from map properties (`0x65`).
5. Add a chain action that starts a mover (`0x5A`).
6. Draw the tag groups as connected outlines.
7. Add a script runner with a small command list.
8. Add a "triggered" flash on the cell for feedback.

## Answers

1. Add `int key` to `trigger_t` and pass the owned keys to `triggers_fire`. `fire_one` returns false when the key is missing, before it sets `fired`.
2. Make a table `static void (*const EFFECTS[])(int tag) = {open_tag, light_tag};` and call `EFFECTS[action](tag)` after checking the action against the table size.
3. Add `TRIGGER_SHOOT` to the kinds. When the ray hits a wall, look up the tag of that wall and fire.
4. Read `kind`, `tag`, `action` and `once` from the properties of each object and pass them to `triggers_add`. Skip objects it refuses.
5. Add action 2 and let `apply` call `mover_trigger` on the mover of that tag.
6. For each cell draw an edge line on every side where the neighbor has a different tag.
7. A command is a number and an argument. The runner keeps an index and a wait timer, and runs commands until it meets a wait. Lesson `0x6E` builds it.
8. Store a timer per tag, set it to 0.3 when an action fires, count it down, and mix white into the cell color while it is above zero.

## What you learned

- Triggers connect events to actions on tagged sector groups.
- A row is kind, tag, action and flags; matching is the whole policy.
- One-shot flags are set on fire and ignored by repeatables.
- The action output is bounded and the caller interprets action ids.
- Walk-over triggers fire on entry, not every frame.
- Tables of data generalize to scripts and to map-authored wiring.

## Next

[Lesson 0x6E - Trigger Chaining](chapter-0x6E-trigger-chaining.md): one event starting a sequence of sector effects.
