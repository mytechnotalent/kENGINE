# Lesson 0x35 - Behavior Tree

> **Before you start:** [Lesson 0x34 - State Machine](chapter-0x34-state-machine.md)
>
> **Goal:** build composable AI from a tree of nodes - sequences, selectors, inverters and leaves - where each tick returns success, failure or running, and a running child resumes where it left off.
>
> **Files:** [`lessons/0x35-behavior-tree/`](../lessons/0x35-behavior-tree/)

Controls: `WASD` move the player, `R` resets the guard, `Esc` exits.

By the end you will be able to explain what a behavior tree is, why it scales better than a flat state machine, how sequence and selector semantics differ, why the running state needs memory, and how a blackboard shares context.

## What you need

- Lesson `0x34` finished
- `clang-format` for the format check

## What a behavior tree is

A **behavior tree** is a tree of behaviors evaluated top-down, left-to-right, every tick:

```
selector
  sequence
    in_range?   -> condition
    attack      -> action
  selector
    sequence
      see?      -> condition
      chase     -> action
    wander      -> action
```

Each node returns one of three statuses:

- **SUCCESS**: finished, good.
- **FAILURE**: finished, bad.
- **RUNNING**: not finished, tick again next frame.

Composites interpret their children's statuses; leaves do the work.

The root ticks each frame. The tree decides what to do by walking itself - the AI logic is the *shape* of the tree, not a pile of branches.

## Why not an FSM

`0x34`'s state machine is flat: every combination of behaviors becomes a state and a row. Adding "attack if in range, otherwise chase if seen, otherwise wander" to an FSM means enumerating transitions between all pairs and handling interrupts.

A behavior tree composes:

- **Reuse:** `see?` and `chase` are subtrees you can move into another behavior.
- **Hierarchy:** priority is expressed by nesting (selector tries children in order).
- **No explosion:** adding "flee if low health" is wrapping a higher-priority selector, not adding N transitions to every state.
- **Readable:** the tree *is* the decision diagram.

FSMs stay better for simple modes, animation, and anything with explicit state that must be saved. BTs dominate complex AI; many games use both.

## The tick

```
tick(node):
  leaf       -> run its function
  inverter   -> flip the child's result
  sequence   -> run children in order
  selector   -> run children until one succeeds
```

The whole tree is walked each tick (or as far as the composites need). It is a depth-first evaluation with early exit.

## Sequence semantics (AND)

A sequence succeeds only if every child succeeds.

- Tick child 0. If it succeeds, tick child 1.
- If a child fails, the sequence fails immediately.
- If a child returns RUNNING, the sequence returns RUNNING and remembers which child.

```
sequence [a, b, c]
a success -> b success -> c running -> RUNNING (at c)
next tick: resume at c, not at a
```

## Selector semantics (OR)

A selector succeeds if any child succeeds.

- Tick child 0. If it fails, try child 1.
- If a child succeeds, the selector succeeds immediately.
- If a child returns RUNNING, the selector returns RUNNING and remembers which child.

```
selector [a, b, c]
a failure -> b running -> RUNNING (at b)
next tick: resume at b
```

## The detail that bites

Both composites advance their child index. The bug waiting there: incrementing *past* a running child.

```c
st = bt_tick(n->kids[n->current++], bb); // wrong on RUNNING
```

After a RUNNING, `current` points at the next child, so the resume skips it - and the running action is never continued. The tests caught exactly this. The fix is to advance only when the child finishes:

```c
bt_status_t st = bt_tick(n->kids[n->current], bb);
n->current += st == BT_SUCCESS;   // in a sequence
```

and reset `current` to zero when the composite returns success or failure, so the next tick starts fresh.

## Inverter

A decorator with one child: success becomes failure, failure becomes success, running stays running. Handy for `not (see?)`.

More decorators follow the same shape: repeat N times, cooldown, time limit, "always succeed".

## Blackboard

Leaves need world data - positions, health, timers. Passing it through every node as an argument works, but a shared **blackboard** is the common design: one context struct that leaves cast from `void *`.

Our leaves take `void *bb` and cast it to the AI context. The tree structure stays generic; the leaves know their game.

## The demo

The guard's tree, in priority order:

1. If the player is in range, attack.
2. Else, if the player is seen, chase.
3. Else, wander.

The action leaves finish in one tick (return SUCCESS), so the tree re-evaluates conditions every frame - leaving `see?` would otherwise stay "running" inside a chase forever. Multi-tick actions return RUNNING and resume, which is what the running test exercises.

## New words

| Word | Meaning |
| --- | --- |
| behavior tree | hierarchical AI of nodes returning status |
| tick | one evaluation of the tree |
| composite | node with children: sequence, selector |
| decorator | node wrapping one child: inverter, repeat |
| leaf | condition or action at the bottom |
| status | success, failure or running |
| sequence | AND of children |
| selector | OR of children |
| running | unfinished, resume next tick |
| blackboard | shared context for leaves |
| condition leaf | returns success or failure, no side effects |
| action leaf | does something, may run for several ticks |

## The code

```
src/
  main.c      <- entry point
  game.c      <- the player, the tick and the drawing
  game.h
  enemy.c     <- the guard's leaves and tree
  enemy.h
  bt.c        <- nodes and tick
  bt.h
tests/
  bt_test.c   <- sequence, sequence failure, selector, early stops,
                 running resume, inverter
  enemy_test.c <- action by distance, no jump when the player is lost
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
// src/bt.h
#ifndef BT_H
#define BT_H

#include <stdbool.h>

// Children per composite in this small tree.
#define BT_CHILDREN 2

/**
 * @brief Result of one tick
 */
typedef enum {
  BT_SUCCESS, // Done, good.
  BT_FAILURE, // Done, bad.
  BT_RUNNING, // Not finished, tick again later.
} bt_status_t;

/**
 * @brief Kinds of node
 */
typedef enum {
  BT_LEAF,     // Calls a function.
  BT_SEQUENCE, // Succeeds when every child succeeds.
  BT_SELECTOR, // Succeeds when any child succeeds.
  BT_INVERTER, // Flips success and failure.
} bt_kind_t;

struct bt_node;

/**
 * @brief Leaf behavior
 */
typedef bt_status_t (*bt_fn)(struct bt_node *n, void *blackboard);

/**
 * @brief One node of the tree
 */
typedef struct bt_node {
  bt_kind_t kind;                    // Node kind.
  bt_fn fn;                          // Leaf behavior.
  struct bt_node *kids[BT_CHILDREN]; // Children.
  int count;                         // Children used.
  int current;                       // Child in progress.
} bt_node_t;

/**
 * @brief Make a leaf node
 *
 * @param fn behavior
 * @return node by value
 */
bt_node_t bt_leaf(bt_fn fn);

/**
 * @brief Make a composite with two children
 *
 * @param kind BT_SEQUENCE or BT_SELECTOR
 * @param a first child
 * @param b second child
 * @return node by value
 */
bt_node_t bt_composite(bt_kind_t kind, bt_node_t *a, bt_node_t *b);

/**
 * @brief Make an inverter around one child
 *
 * @param child child
 * @return node by value
 */
bt_node_t bt_inverter(bt_node_t *child);

/**
 * @brief Run one tick of the tree
 *
 * @param n root or subtree
 * @param blackboard shared context
 * @return status of this subtree
 */
bt_status_t bt_tick(bt_node_t *n, void *blackboard);

#endif // BT_H
```

```c
// src/bt.c
#include "bt.h"

bt_node_t bt_leaf(bt_fn fn) {
  bt_node_t n = {0};
  n.kind = BT_LEAF, n.fn = fn;
  return n;
}

bt_node_t bt_composite(bt_kind_t kind, bt_node_t *a, bt_node_t *b) {
  bt_node_t n = {0};
  n.kind = kind, n.kids[0] = a, n.kids[1] = b, n.count = 2;
  return n;
}

bt_node_t bt_inverter(bt_node_t *child) {
  bt_node_t n = {0};
  n.kind = BT_INVERTER, n.kids[0] = child, n.count = 1;
  return n;
}

/**
 * @brief Flip a status, leaving RUNNING alone
 *
 * @param st status
 * @return flipped status
 */
static bt_status_t invert(bt_status_t st) {
  if (st == BT_SUCCESS)
    return BT_FAILURE;
  return st == BT_FAILURE ? BT_SUCCESS : BT_RUNNING;
}

/**
 * @brief Run one sequence child
 *
 * @param n sequence
 * @param bb blackboard
 * @return child status
 */
static bt_status_t step_sequence(bt_node_t *n, void *bb) {
  bt_status_t st = bt_tick(n->kids[n->current], bb);
  n->current += st == BT_SUCCESS;
  return st;
}

/**
 * @brief Tick a sequence, resuming the running child
 *
 * @param n sequence
 * @param bb blackboard
 * @return status
 */
static bt_status_t tick_sequence(bt_node_t *n, void *bb) {
  bt_status_t st = BT_SUCCESS;
  while (st == BT_SUCCESS && n->current < n->count)
    st = step_sequence(n, bb);
  if (st != BT_RUNNING)
    n->current = 0;
  return st;
}

/**
 * @brief Run one selector child
 *
 * @param n selector
 * @param bb blackboard
 * @return child status
 */
static bt_status_t step_selector(bt_node_t *n, void *bb) {
  bt_status_t st = bt_tick(n->kids[n->current], bb);
  n->current += st == BT_FAILURE;
  return st;
}

/**
 * @brief Tick a selector, resuming the running child
 *
 * @param n selector
 * @param bb blackboard
 * @return status
 */
static bt_status_t tick_selector(bt_node_t *n, void *bb) {
  bt_status_t st = BT_FAILURE;
  while (st == BT_FAILURE && n->current < n->count)
    st = step_selector(n, bb);
  if (st != BT_RUNNING)
    n->current = 0;
  return st;
}

bt_status_t bt_tick(bt_node_t *n, void *bb) {
  if (n->kind == BT_LEAF)
    return n->fn(n, bb);
  if (n->kind == BT_INVERTER)
    return invert(bt_tick(n->kids[0], bb));
  return n->kind == BT_SEQUENCE ? tick_sequence(n, bb) : tick_selector(n, bb);
}
```

```c
// src/enemy.h
#ifndef ENEMY_H
#define ENEMY_H

#include "bt.h"
#include "raylib.h"

/**
 * @brief Shared context for every leaf
 */
typedef struct {
  Vector2 player;     // Player center.
  Vector2 enemy;      // Enemy center.
  Vector2 home;       // Center of the wander circle.
  float sight;        // Sight radius.
  float range;        // Attack radius.
  float dt;           // Frame time.
  float phase;        // Wander phase in radians.
  float flash;        // Seconds spent attacking.
  const char *action; // Last executed leaf.
} ai_ctx_t;

/**
 * @brief Build the guard's tree
 *
 * The nodes live inside the module, so every call returns the same tree.
 *
 * @param none
 * @return root node to tick with an ai_ctx_t
 */
bt_node_t *enemy_tree(void);

#endif // ENEMY_H
```

```c
// src/enemy.c
#include "enemy.h"
#include "raymath.h"
#include <math.h>

// Speeds in pixels per second.
#define CHASE_SPEED 160.0f
#define WANDER_SPEED 90.0f
// Radius of the wander circle in pixels.
#define WANDER_R 60.0f

// Leaves.
static bt_node_t n_range, n_attack, n_see, n_chase, n_wander;
// Composites.
static bt_node_t seq_attack, seq_chase, sel_chase, root;

/**
 * @brief Whether the player is in attack range
 *
 * @param n node, unused
 * @param bb context
 * @return success in range, failure otherwise
 */
static bt_status_t in_range(bt_node_t *n, void *bb) {
  ai_ctx_t *c = bb;
  (void)n;
  return Vector2Distance(c->player, c->enemy) < c->range ? BT_SUCCESS
                                                         : BT_FAILURE;
}

/**
 * @brief Whether the player is within sight
 *
 * @param n node, unused
 * @param bb context
 * @return success in sight, failure otherwise
 */
static bt_status_t see(bt_node_t *n, void *bb) {
  ai_ctx_t *c = bb;
  (void)n;
  return Vector2Distance(c->player, c->enemy) < c->sight ? BT_SUCCESS
                                                         : BT_FAILURE;
}

/**
 * @brief Attack for one tick
 *
 * @param n node, unused
 * @param bb context
 * @return always success
 */
static bt_status_t attack(bt_node_t *n, void *bb) {
  ai_ctx_t *c = bb;
  (void)n;
  c->action = "attack", c->flash += c->dt;
  return BT_SUCCESS;
}

/**
 * @brief Take one chase step
 *
 * @param n node, unused
 * @param bb context
 * @return always success
 */
static bt_status_t chase(bt_node_t *n, void *bb) {
  ai_ctx_t *c = bb;
  (void)n;
  c->action = "chase", c->flash = 0.0f;
  c->enemy = Vector2MoveTowards(c->enemy, c->player, CHASE_SPEED * c->dt);
  return BT_SUCCESS;
}

/**
 * @brief The point on the wander circle for the current phase
 *
 * @param c context
 * @return point in pixels
 */
static Vector2 wander_goal(const ai_ctx_t *c) {
  return (Vector2){c->home.x + cosf(c->phase) * WANDER_R,
                   c->home.y + sinf(c->phase) * WANDER_R};
}

/**
 * @brief Walk toward a point that circles around home
 *
 * @param n node, unused
 * @param bb context
 * @return always success
 */
static bt_status_t wander(bt_node_t *n, void *bb) {
  ai_ctx_t *c = bb;
  (void)n;
  c->action = "wander", c->flash = 0.0f, c->phase += c->dt;
  c->enemy = Vector2MoveTowards(c->enemy, wander_goal(c), WANDER_SPEED * c->dt);
  return BT_SUCCESS;
}

/**
 * @brief Build the leaf nodes
 *
 * @param none
 * @return none
 */
static void make_leaves(void) {
  n_range = bt_leaf(in_range);
  n_attack = bt_leaf(attack);
  n_see = bt_leaf(see);
  n_chase = bt_leaf(chase);
  n_wander = bt_leaf(wander);
}

bt_node_t *enemy_tree(void) {
  make_leaves();
  seq_attack = bt_composite(BT_SEQUENCE, &n_range, &n_attack);
  seq_chase = bt_composite(BT_SEQUENCE, &n_see, &n_chase);
  sel_chase = bt_composite(BT_SELECTOR, &seq_chase, &n_wander);
  root = bt_composite(BT_SELECTOR, &seq_attack, &sel_chase);
  return &root;
}
```

```c
// src/game.c
#include "game.h"
#include "bt.h"
#include "enemy.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Sight and attack radii in pixels.
#define SIGHT 240.0f
#define RANGE 70.0f
// Player speed in pixels per second.
#define PLAYER_SPEED 260.0f
// Half the player square.
#define HALF 10.0f

// World state.
static ai_ctx_t ctx = {.player = {400, 225},
                       .home = {600, 225},
                       .sight = SIGHT,
                       .range = RANGE,
                       .action = "idle"};
// Root of the guard's behavior tree.
static bt_node_t *root;

/**
 * @brief Put the guard back home
 *
 * @param none
 * @return none
 */
static void reset(void) {
  ctx.enemy = ctx.home;
  ctx.phase = 0.0f;
  ctx.flash = 0.0f;
}

/**
 * @brief Move the player with the keys
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_player(float dt) {
  float dx = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  float dy = (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W));
  ctx.player.x = Clamp(ctx.player.x + dx * PLAYER_SPEED * dt, HALF,
                       (float)SCREEN_W - HALF);
  ctx.player.y = Clamp(ctx.player.y + dy * PLAYER_SPEED * dt, HALF,
                       (float)SCREEN_H - HALF);
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  ctx.dt = GetFrameTime();
  update_player(ctx.dt);
  bt_tick(root, &ctx);
  if (IsKeyPressed(KEY_R))
    reset();
}

/**
 * @brief Draw the ranges, the player and the enemy
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  DrawCircleLines((int)ctx.enemy.x, (int)ctx.enemy.y, ctx.sight, LIGHTGRAY);
  DrawCircleLines((int)ctx.enemy.x, (int)ctx.enemy.y, ctx.range,
                  Fade(ORANGE, 0.5f));
  DrawRectangleV((Vector2){ctx.player.x - HALF, ctx.player.y - HALF},
                 (Vector2){HALF * 2, HALF * 2}, BLUE);
  DrawCircleV(ctx.enemy, 14.0f + 3.0f * sinf(ctx.flash * 12.0f), MAROON);
}

/**
 * @brief Draw the action and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("action: %s", ctx.action), 10, 10, 16, DARKGRAY);
  DrawText("WASD move   R reset   Esc quit", 10, 30, 16, GRAY);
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
  draw_world();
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
 * @brief Open the window and build the tree
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x35: Behavior Tree");
  reset();
  root = enemy_tree();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x35-behavior-tree
make run
```

Move the player into the sight circle: the guard chases. Get inside the orange range circle: it attacks. Leave: chase, then wander.

## Line by line

### `bt_status_t` and `bt_kind_t`

Three statuses and four node kinds. The enum sentinels are not needed here because the kind is checked explicitly.

### `bt_node_t`

Kind, an optional leaf function, up to two child pointers, a count, and `current` - the memory that makes RUNNING resumable. `current` is per node, so each composite remembers its own progress.

### `bt_leaf`, `bt_composite`, `bt_inverter`

Constructors returning the struct by value. Children are pointers, so the child structs must outlive the parent - the game stores them as statics. A local child would dangle.

### `invert`

Success and failure swap; running passes through, because an unfinished child is unfinished either way.

### `step_sequence` and `tick_sequence`

`step_sequence` ticks the current child and advances only on success. `tick_sequence` loops while children succeed, resets on any terminal result, and returns RUNNING with `current` at the unfinished child. On the next tick the loop starts there - resumption for free.

### `step_selector` and `tick_selector`

Mirror image: advance only on failure, loop while children fail, reset on terminal results.

### `bt_tick`

Dispatch: leaf calls its function, inverter flips one child, composite chooses sequence or selector. Seven lines, because each case is a call.

### The leaves

Conditions return success or failure from a distance test. Actions set `action` and mutate the context, returning SUCCESS so the tree re-evaluates next tick.

`wander` has a goal point that travels around a circle of radius 60 with its center at home. The guard *walks toward* that point at 90 pixels per second, which is 1.5 pixels per frame at 60 FPS. Placing the guard directly on the circle would be shorter, and wrong: after a long chase it could be 600 pixels away, and it would vanish and reappear at home in a single frame. Moving by speed times time means no leaf can ever make it jump.

### `make_leaves` and `enemy_tree`

Build bottom-up: leaves first, then sequences, then selectors, then the root. The order matters because composites store child pointers.

### `update`

Store `dt` in the context (leaves have no dt parameter), move the player, tick the root, reset on `R`. One tick per frame.

## Under the hood

- **The running state is the point.** It lets an action span frames - a jump, an animation, a path - and resume without restarting. That memory is what distinguishes a BT from a pure decision tree.
- **Conditions re-evaluated.** Because our actions finish immediately, conditions are re-checked every tick. If `chase` returned RUNNING, `see?` would not be re-checked until chase finished - sometimes desired, sometimes a bug. Interrupts and "observer" decorators handle the latter.
- **Decorators are the extension point.** Repeat, retry, cooldown, timeout, interrupt, probability - each wraps one child and transforms its status.
- **Parallel nodes** tick several children per frame and combine results, for "move while shooting".
- **Blackboards** can be global, per-agent or scoped; typed accessors beat casting everywhere.
- **BT vs FSM vs GOAP.** BTs compose behaviors and are easy to read and extend; FSMs are simple and explicit; goal-oriented planners search for a sequence of actions to satisfy a goal. Big games mix BTs for structure with utility scoring for choices.
- **Performance.** Each tick visits at most the nodes on the active path plus siblings tried; O(tree size) worst case, typically small. Thousands of agents are fine.
- **Debugging.** Printing the tick path, or drawing the tree with statuses, is how BTs stay understandable - they can grow huge.
- **Serialization.** Saving AI state means saving the running path (`current` per node) plus the blackboard.

## Testing

`make test` runs `tests/bt_test.c` against the real `bt.c`, with a leaf that returns scripted statuses:

- a sequence succeeds when both children succeed
- a sequence that fails at its second child fails and resets its index
- a selector tries its second child when the first fails
- a sequence whose first child fails never calls the second, and a selector whose first child succeeds never calls the second (the call count proves it)
- a running child is resumed, not restarted (the call count proves it)
- the inverter flips success and failure and leaves running alone

The running test is the one that caught the `current++` bug: the second tick skipped the running child entirely. Fixing it made the test pass and the semantics correct.

It also runs `tests/enemy_test.c` against the real `enemy.c`: a player 50 pixels away is attacked, 100 is chased, 500 is ignored, and a guard who loses the player walks the 600 pixels home without ever moving more than 1.6 pixels in one frame.

## Common mistakes

- **Advancing past a running child.** Resume skips it (the bug here).
- **Not resetting `current` after success or failure.** The next tick starts mid-tree.
- **Treating RUNNING as success.** Parents then continue past an unfinished child.
- **Storing children locally.** Composite nodes hold pointers; the children must outlive them.
- **Conditions with side effects.** They should be pure so re-evaluation is safe.
- **Actions that never finish.** The tree stays stuck in RUNNING forever.
- **An inverter over RUNNING expected to flip.** It passes through.
- **Priority in the wrong order.** A selector tries children in array order.
- **No way to interrupt a running action.** Add an observer or a check at the action itself.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Stay far away: the guard walks in a circle. Come closer: it chases. Come very close: it attacks and pulses.
- Run away from a chase: the guard walks home and never jumps.
- `make test` runs two programs, one for the tree and one for the guard.
- You can say why `current` must not move on after RUNNING: the unfinished child would be skipped.

## Exercises

1. Add a `repeat` decorator that runs its child N times.
2. Add a cooldown decorator.
3. Make `chase` return RUNNING for a fixed number of frames and observe the resume.
4. Add an interrupt: re-check `see?` while running.
5. Add a parallel node for "move and shoot".
6. Draw the tree with each node's last status.
7. Load the tree structure from a text file.
8. Convert the demo to a utility-scored selector.

## Answers

1. Keep a counter in the node. When the child succeeds, add one; return RUNNING until it reaches N, then reset it and return SUCCESS. Decide what a failure does: most trees stop and return FAILURE.
2. Store the time when the child last succeeded. Until the cooldown has passed, return FAILURE without calling the child. FAILURE is the useful answer, because a selector then tries its next child.
3. Add a frame counter to the context. While it is below 30, return RUNNING; then reset it and return SUCCESS. You will see that the guard keeps chasing for up to 30 frames after you are gone, because `see?` is not asked again.
4. Write a sequence that starts from its first child on every tick and does not remember its place. `see?` then runs each frame, and when it fails, the sequence fails and the wander branch takes over.
5. Tick both children every frame and combine the answers: FAILURE if one fails, SUCCESS if both succeed, else RUNNING. Remember which child has already finished, or it starts again while the other one is still busy.
6. Save the status in the node at the end of `bt_tick` and clear all of them at the start of the frame. Draw green, red, yellow, and gray for nodes that were not reached. The gray ones show where the tree stopped early.
7. Write one node per line and indent the children. A table maps leaf names to functions. Children must stay at a fixed address, so put all nodes in one array that never moves.
8. Give every action a score, for example attack 1.0 in range, chase `1 - distance / sight`, wander 0.1, and run the highest. Behavior changes smoothly with the numbers, but it is harder to see why the guard chose something.

## What you learned

- A behavior tree evaluates a node hierarchy every tick, each node returning success, failure or running.
- Sequences are ANDs that stop on failure; selectors are ORs that stop on success.
- RUNNING plus a per-node `current` index makes multi-frame actions resumable.
- Advancing past a running child is the classic bug.
- Inverters and other decorators transform child statuses.
- A blackboard shares world context with leaves.
- Trees compose better than flat FSMs for complex AI, at the cost of more machinery.

## Next

[Lesson 0x36 - Pathfinding](chapter-0x36-pathfinding.md): finding the shortest route through a grid with breadth-first search.
