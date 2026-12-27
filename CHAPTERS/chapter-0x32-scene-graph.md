# Lesson 0x32 - Scene Graph

> **Before you start:** [Lesson 0x31 - Entity Component System](chapter-0x31-entity-component-system.md)
>
> **Goal:** represent a hierarchy of objects where each node has a local transform and inherits its parent's. World transform = parent world x local. Reparent safely without creating cycles, and animate a solar system where rotating a parent moves its children.
>
> **Files:** [`lessons/0x32-scene-graph/`](../lessons/0x32-scene-graph/)

Controls: `Space` pauses, `Esc` exits.

By the end you will be able to explain local vs world space, how transforms compose down a hierarchy, how a parent's rotation moves its children, why cycles must be rejected, and why real engines cache world matrices.

## What you need

- Lesson `0x31` finished
- `clang-format` for the format check

## What a scene graph is

A **scene graph** is a forest of nodes. Each node stores a transform *relative to its parent*, and its position in the world is the product of every ancestor's transform:

```
sun (root)
  planet (local 120, 0)
    moon (local 50, 0)
    moon (local 0, 50)
```

```
world(planet) = world(sun) * local(planet)
world(moon)   = world(planet) * local(moon)
              = world(sun) * local(planet) * local(moon)
```

Move the sun and everything moves. Rotate the planet and its moons swing around it. Each node only describes its own small motion - the hierarchy composes the rest.

This structure is everywhere: character skeletons (bones as nodes), UI panels inside panels, a weapon attached to a hand, a camera rig with a boom arm, planets.

## Local and world space

- **Local space** (also called model space): coordinates relative to the parent.
- **World space**: absolute coordinates in the scene.

A node's local transform is expressed as a matrix (`0x0D`):

```
local = translate(pos) * rotate(rot) * scale(scale)
```

Order matters: translate, then rotate, then scale means the node is scaled around its own origin, rotated, then placed. Multiply in a different order and the object orbits instead of spinning - the exact lesson of `0x0D`'s `T*R` vs `R*T`.

The world matrix is the parent's world times this local:

```c
mat3_t scene_world(const scene_t *s, int i) {
  mat3_t local = scene_local(s, i);
  int parent = s->nodes[i].parent;
  if (parent < 0)
    return local;
  return mat3_mul(scene_world(s, parent), local);
}
```

Recursive, five lines. A child's position in world space is `mat3_apply(world, (0,0))`.

## The node

```c
typedef struct {
  Vector2 pos;      // Local position.
  float rot;        // Local rotation in radians.
  float scale;      // Local uniform scale.
  int parent;       // Parent, -1 for a root.
  int first_child;  // First child, -1 when none.
  int next_sibling; // Next sibling, -1 when none.
  bool alive;       // Slot in use.
} node_t;
```

Children form a linked list: a node points at its first child, and each child points at the next sibling. That avoids a fixed child array per node and makes prepending O(1), at the cost of traversal and removal being pointer walks.

```
parent.first_child -> c1 -> c2 -> c3 -> -1
```

Each child's `parent` points back, so the tree can be walked both ways.

## Reparenting

Moving a node means unlinking it from its old parent's list and linking it at the front of the new one:

```c
detach_node(s, child);
link_front(s, parent, child);
```

`detach_node` walks the old sibling list, removes the link, and clears `parent`/`next_sibling`. `link_front` sets the new parent, points the child at the old first child, and makes it the new first child.

## Cycles

A cycle - A parent of B, B parent of A - would make `scene_world` recurse forever and crash. Attaching must reject it.

A move creates a cycle exactly when the new parent is already a descendant of the child. Equivalently, when the child is an ancestor of the new parent:

```c
static bool is_ancestor(const scene_t *s, int maybe, int of) {
  for (int p = s->nodes[of].parent; p >= 0; p = s->nodes[p].parent)
    if (p == maybe)
      return true;
  return false;
}
```

Walk up from the proposed parent; if the child appears, refuse. Also refuse `child == parent` and out-of-range indices.

```
attach(child, parent)

attach(planet, sun) is fine: the planet now hangs under the sun.
attach(sun, planet) afterwards would cycle: the sun is an ancestor of the planet.
```

Validation before mutation: check everything, then change links. A half-done attach corrupts the list.

## Caching

`scene_world` recomputes the whole chain on every call - O(depth) per node, O(n * depth) per frame. That is fine for 64 nodes.

Real engines cache each node's world matrix and mark it **dirty** when a local transform or parent changes. A traversal propagates dirtiness to descendants and recomputes only those. For thousands of nodes that is the difference between smooth and stuttering.

## The demo

A sun at the center, a planet as its child, and two moons as children of the planet. Each node spins:

```
sun.rot    += 0.3 * dt   -> the planet orbits slowly
planet.rot += 1.2 * dt   -> the moons orbit faster
moon.rot   += 2.0 * dt   -> each moon spins on its own
```

Every node is drawn as a circle at its world position plus a line from its parent. The planet orbits the sun because its *local* position is fixed and its parent rotates. Press `Space` to freeze and inspect the layout.

## New words

| Word | Meaning |
| --- | --- |
| scene graph | forest of nodes with parent/child transforms |
| local space | coordinates relative to the parent |
| world space | absolute coordinates |
| transform | translation, rotation and scale |
| hierarchy | parent-child structure |
| reparent | move a node to a new parent |
| cycle | a node that is its own ancestor |
| sibling list | linked list of a parent's children |
| dirty flag | mark a cached value as stale |
| propagate | push changes from parent to descendants |

## The code

```
src/
  main.c      <- entry point
  game.c      <- sun, planet and moons
  game.h
  scene.c     <- hierarchy and world transforms
  scene.h
  mat3.c      <- 3x3 transforms, reused from 0x0D
  mat3.h
tests/
  scene_test.c <- root, translate, rotate, scale, attach/detach,
                   cycles, children, capacity
```

`mat3.c/.h` are identical to Lesson `0x0D` and are not repeated here.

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
// src/scene.h
#ifndef SCENE_H
#define SCENE_H

#include "mat3.h"
#include "raylib.h"
#include <stdbool.h>

// Maximum nodes.
#define SCENE_MAX 64

/**
 * @brief One node with a local transform
 */
typedef struct {
  Vector2 pos;      // Local position.
  float rot;        // Local rotation in radians.
  float scale;      // Local uniform scale.
  int parent;       // Parent, -1 for a root.
  int first_child;  // First child, -1 when none.
  int next_sibling; // Next sibling, -1 when none.
  bool alive;       // Slot in use.
} node_t;

/**
 * @brief A forest of nodes
 */
typedef struct {
  node_t nodes[SCENE_MAX]; // Slots.
  int count;               // Slots used.
} scene_t;

/**
 * @brief Empty the scene
 *
 * @param s scene
 * @return none
 */
void scene_init(scene_t *s);

/**
 * @brief Add a node, attached to a parent when given
 *
 * @param s scene
 * @param parent parent index, -1 for a root
 * @param pos local position
 * @return node index, or -1 on failure
 */
int scene_add(scene_t *s, int parent, Vector2 pos);

/**
 * @brief Move a node under a new parent
 *
 * @param s scene
 * @param child node to move
 * @param parent new parent
 * @return false on invalid indices, self-attach or a cycle
 */
bool scene_attach(scene_t *s, int child, int parent);

/**
 * @brief Detach a node from its parent
 *
 * @param s scene
 * @param child node
 * @return false when it is not attached
 */
bool scene_detach(scene_t *s, int child);

/**
 * @brief Local transform as a matrix
 *
 * @param s scene
 * @param i node
 * @return translation times rotation times scale
 */
mat3_t scene_local(const scene_t *s, int i);

/**
 * @brief World transform, the product of every ancestor's local
 *
 * @param s scene
 * @param i node
 * @return world matrix
 */
mat3_t scene_world(const scene_t *s, int i);

/**
 * @brief Number of direct children
 *
 * @param s scene
 * @param i node
 * @return child count
 */
int scene_children(const scene_t *s, int i);

#endif // SCENE_H
```

```c
// src/scene.c
#include "scene.h"

void scene_init(scene_t *s) { s->count = 0; }

/**
 * @brief Whether an index names a live node
 *
 * @param s scene
 * @param i index
 * @return true when valid
 */
static bool node_ok(const scene_t *s, int i) {
  return i >= 0 && i < s->count && s->nodes[i].alive;
}

/**
 * @brief Initialize one slot
 *
 * @param n node
 * @param pos local position
 * @return none
 */
static void node_new(node_t *n, Vector2 pos) {
  *n = (node_t){pos, 0.0f, 1.0f, -1, -1, -1, true};
}

/**
 * @brief Whether a node is an ancestor of another
 *
 * @param s scene
 * @param maybe possible ancestor
 * @param of descendant
 * @return true when maybe is above of
 */
static bool is_ancestor(const scene_t *s, int maybe, int of) {
  for (int p = s->nodes[of].parent; p >= 0; p = s->nodes[p].parent)
    if (p == maybe)
      return true;
  return false;
}

/**
 * @brief Remove a child from one parent's list
 *
 * @param s scene
 * @param parent parent
 * @param child child
 * @return none
 */
static void unlink_child(scene_t *s, int parent, int child) {
  int *link = &s->nodes[parent].first_child;
  while (*link >= 0 && *link != child)
    link = &s->nodes[*link].next_sibling;
  if (*link == child)
    *link = s->nodes[child].next_sibling;
}

/**
 * @brief Unlink a node from its parent
 *
 * @param s scene
 * @param child node
 * @return none
 */
static void detach_node(scene_t *s, int child) {
  int p = s->nodes[child].parent;
  if (p >= 0)
    unlink_child(s, p, child);
  s->nodes[child].parent = -1;
  s->nodes[child].next_sibling = -1;
}

/**
 * @brief Whether an attach is legal
 *
 * @param s scene
 * @param child node to move
 * @param parent new parent
 * @return true when both exist, differ and form no cycle
 */
static bool can_attach(const scene_t *s, int child, int parent) {
  if (!node_ok(s, child) || !node_ok(s, parent) || child == parent)
    return false;
  return !is_ancestor(s, child, parent);
}

int scene_add(scene_t *s, int parent, Vector2 pos) {
  if (s->count >= SCENE_MAX)
    return -1;
  int i = s->count++;
  node_new(&s->nodes[i], pos);
  return parent >= 0 && !scene_attach(s, i, parent) ? -1 : i;
}

/**
 * @brief Put a node at the front of a parent's child list
 *
 * @param s scene
 * @param parent parent
 * @param child child
 * @return none
 */
static void link_front(scene_t *s, int parent, int child) {
  s->nodes[child].parent = parent;
  s->nodes[child].next_sibling = s->nodes[parent].first_child;
  s->nodes[parent].first_child = child;
}

bool scene_attach(scene_t *s, int child, int parent) {
  if (!can_attach(s, child, parent))
    return false;
  detach_node(s, child);
  link_front(s, parent, child);
  return true;
}

bool scene_detach(scene_t *s, int child) {
  if (!node_ok(s, child) || s->nodes[child].parent < 0)
    return false;
  detach_node(s, child);
  return true;
}

mat3_t scene_local(const scene_t *s, int i) {
  const node_t *n = &s->nodes[i];
  mat3_t m = mat3_translate(n->pos.x, n->pos.y);
  return mat3_mul(mat3_mul(m, mat3_rotate(n->rot)),
                  mat3_scale(n->scale, n->scale));
}

mat3_t scene_world(const scene_t *s, int i) {
  mat3_t local = scene_local(s, i);
  int parent = s->nodes[i].parent;
  if (parent < 0)
    return local;
  return mat3_mul(scene_world(s, parent), local);
}

int scene_children(const scene_t *s, int i) {
  if (!node_ok(s, i))
    return 0;
  int n = 0;
  for (int c = s->nodes[i].first_child; c >= 0; c = s->nodes[c].next_sibling)
    ++n;
  return n;
}
```

```c
// src/game.c
#include "game.h"
#include "scene.h"
#include "raylib.h"

// Rotation speeds in radians per second per node.
static const float SPEEDS[] = {0.3f, 1.2f, 2.0f, 2.6f};
// Colors by node.
static const Color COLORS[] = {GOLD, BLUE, LIGHTGRAY, MAROON};

// The hierarchy.
static scene_t scene;
// Animation paused.
static bool paused;

/**
 * @brief Scale the sun and the planet
 *
 * @param planet planet node
 * @return none
 */
static void scale_nodes(int planet) {
  scene.nodes[planet].scale = 0.7f;
  scene.nodes[0].scale = 1.4f;
}

/**
 * @brief Build the sun, planet and two moons
 *
 * @param none
 * @return none
 */
static void build(void) {
  scene_init(&scene);
  int sun = scene_add(&scene, -1, (Vector2){400, 225});
  int planet = scene_add(&scene, sun, (Vector2){120, 0});
  scene_add(&scene, planet, (Vector2){50, 0});
  scene_add(&scene, planet, (Vector2){0, 50});
  scale_nodes(planet);
}

/**
 * @brief World position of a node
 *
 * @param i node
 * @return position in screen pixels
 */
static Vector2 world_pos(int i) {
  return mat3_apply(scene_world(&scene, i), (Vector2){0, 0});
}

/**
 * @brief Draw one node and the link to its parent
 *
 * @param i node
 * @return none
 */
static void draw_node(int i) {
  Vector2 p = world_pos(i);
  DrawCircleV(p, scene.nodes[i].scale * 10.0f, COLORS[i % 4]);
  if (scene.nodes[i].parent >= 0)
    DrawLineV(world_pos(scene.nodes[i].parent), p, LIGHTGRAY);
}

/**
 * @brief Draw every live node
 *
 * @param none
 * @return none
 */
static void draw_nodes(void) {
  for (int i = 0; i < scene.count; ++i)
    if (scene.nodes[i].alive)
      draw_node(i);
}

/**
 * @brief Spin the nodes and read the pause key
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  if (!paused)
    for (int i = 0; i < 4; ++i)
      scene.nodes[i].rot += SPEEDS[i] * dt;
  if (IsKeyPressed(KEY_SPACE))
    paused = !paused;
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
  draw_nodes();
  DrawText("Space: pause   Esc: quit", 10, 10, 16, GRAY);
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

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x32: Scene Graph");
  build();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x32-scene-graph
make run
```

Press `Space` to freeze: the moons stop mid-orbit and you can trace the hierarchy.

## Line by line

### `node_t`

A local transform (position, rotation, scale) plus three links: parent, first child, next sibling. `alive` reserves the slot.

The three links make a tree: walk down through children, sideways through siblings, up through parents.

### `node_ok`

Index in range and alive - the guard every public function starts with.

### `node_new`

Identity-ish defaults: given position, no rotation, scale 1, no links, alive. A compound literal fills the struct.

### `is_ancestor`

Walk up from `of` through parents; if `maybe` appears, it is above. Terminates at `-1`. A cycle in the existing tree would loop forever, which is exactly why attach prevents cycles in the first place.

### `unlink_child`

A pointer-to-pointer walk: `link` points at the field holding the child, so `*link = ...` rewires whichever pointer led there - the parent's `first_child` or a sibling's `next_sibling`. The same trick as a linked-list remove.

### `detach_node`

Remove from the old list, clear both links. Safe on a root because of the `p >= 0` check.

### `can_attach`

Both nodes valid, not the same, and no cycle. Everything is checked before anything changes.

### `link_front`

Three assignments: new parent, push the old first child down, become the first child.

### `scene_add`

Capacity, take a slot, initialize, and optionally attach. If the attach fails (bad parent), the slot is left allocated but unattached and `-1` is returned - a small leak of a slot, acceptable in a fixed pool; returning the node as a root would be an alternative.

### `scene_attach` and `scene_detach`

Validate, rewire, report. Detach refuses roots.

### `scene_local`

`T * R * S` - the composition from `0x0D`. Scale, then rotate, then translate when applied to a point.

### `scene_world`

The recursive product up the chain. Depth is bounded by the node count (a tree), and cycles are impossible by construction, so the recursion terminates.

### `scene_children`

Walks the sibling list counting - O(children).

### The game

`build` creates four nodes. `world_pos` applies the world matrix to the node's origin. `draw_node` draws the circle and the line to its parent, so the hierarchy is visible. `update` spins each node by its own speed; because children inherit, spinning the sun orbits the planet and spinning the planet orbits its moons.

## Under the hood

- **Matrix composition order.** `world = parent * local` with column vectors means local applies first, then parent - exactly what "relative to the parent" means. Reversing the product makes children move independently.
- **3D skeletons** are hierarchies of bones, each with a local transform; animation sets the local rotations and the world matrices are the skinning transforms. This lesson is the 2D miniature of that.
- **Caching and dirty flags.** Recomputing every world matrix per query is O(n * depth). Engines store the world matrix per node and recompute only when local or parent changed, propagating a dirty flag down.
- **Topological order.** With caching, parents must update before children: depth-first traversal from the roots.
- **Inverse transforms.** Picking an object under the mouse goes screen -> world -> local, using the inverse of the world matrix. `mat3` inversion is an exercise.
- **Scene graph vs ECS.** `0x31` stores components in flat arrays for systems to stream; a scene graph stores relationships. Engines combine them: entities with a parent component, transformed in a hierarchy system.
- **Decomposition.** A matrix can be decomposed back into position, rotation and scale (for rigid transforms); shears are not representable as TRS. Storing TRS keeps editing simple.
- **Memory.** `node_t` is 32 bytes on arm64: 8 for the position, 4 each for rotation, scale and the three links, and 1 for `alive`, rounded up to a multiple of 4. 64 nodes take 2,048 bytes, exactly 2 KB. The linked list costs pointer chasing versus a contiguous child array.
- **Deep hierarchies.** Recursion is fine at 64 nodes; at thousands, an iterative traversal avoids stack growth.

## Testing

`make test` runs `tests/scene_test.c` against the real `scene.c`:

- a root's world equals its local
- a child inherits translation (110 from 100 + 10)
- a parent rotation rotates the child's offset (10 along x becomes 10 along y at 90 degrees)
- a parent scale multiplies the offset
- attaching moves a node and detaching restores it
- cycles, self-attach and bad indices are refused
- child counts follow the sibling list after detach
- adding stops at `SCENE_MAX`

The rotation test is the key one: it proves world transforms multiply rather than add.

## Common mistakes

- **Multiplying in the wrong order.** Child transforms do not inherit.
- **Forgetting to unlink before relinking.** Sibling lists corrupt.
- **Allowing cycles.** Infinite recursion in `scene_world`.
- **Mutating before validating.** A rejected attach can leave half-linked nodes.
- **Using local coordinates for drawing.** Everything piles at the parent's origin.
- **Recomputing world matrices per query in a large scene.** Cache with dirty flags.
- **Storing only a matrix and editing it.** Decomposition is lossy; store TRS.
- **Forgetting the parent when scaling.** Children scale unexpectedly - sometimes intended, sometimes not.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The outer shapes turn around their parents, which turn around the root.
- `Space` stops everything and starts it again at the same place.
- `make test` passes, including the refusal to make a node its own ancestor.
- You can multiply by hand: a child at (10, 0) under a parent at (100, 50) is at (110, 50) in the world.

## Exercises

1. Add `scene_remove` that reparents children to the removed node's parent.
2. Implement `mat3_inverse` and convert a world point back to local.
3. Add dirty flags and cache world matrices.
4. Build a 3D scene graph with `mat4` and a bone-like chain.
5. Add a "look at" node that orients toward another's world position.
6. Limit recursion depth and report a cycle if exceeded (defense in depth).
7. Serialize the hierarchy to a file and reload it.
8. Attach a UI panel to an entity's projected screen position.

## Answers

1. For each child of the removed node, multiply the node's local transform into the child's, so it stays in place on the screen. Then link it to the node's parent, and free the node last.
2. For a matrix made of a rotation, a scale and a move, invert the 2x2 part (swap the diagonal, negate the other two, divide by the determinant) and apply it to the negated move. A scale of 0 has no inverse: report it. Test that inverse times matrix gives the identity.
3. Set a flag on a node and all its children when its local transform changes. Asking for the world matrix computes it only when the flag is set. A tree where nothing moves then costs almost nothing.
4. Store a `mat4` per node, with position, rotation and scale. For an arm, make the lower arm a child of the upper arm, with its position at the elbow. Turning the upper arm carries everything below it.
5. Take both world positions and compute `atan2f(dy, dx)`. This is a world angle; subtract the parent's world rotation before storing it as the local one.
6. Pass the depth along and stop at the number of nodes: a tree of 64 nodes cannot be deeper than 64. If it gets that far, there is a cycle. Log it and return the identity.
7. Write one line per node with its index, its parent's index and its transform, parents before children. While reading, the parent then always exists already. Refuse a parent index that is not smaller than the node's own.
8. Take the world position of the node, turn it into a screen position with the camera, and draw the panel there plus an offset. The panel is not a child of the node, or it would turn and scale with it.

## What you learned

- A scene graph composes local transforms down a hierarchy: world = parent world * local.
- Local space is relative to the parent; world space is absolute.
- Children inherit translation, rotation and scale from every ancestor.
- Child lists can be sibling linked lists, making reparent O(1).
- Cycles must be rejected before mutating, or world queries recurse forever.
- Caching world matrices with dirty flags is the performance step.
- The same structure models planets, skeletons, UI and camera rigs.

## Next

[Lesson 0x33 - Spatial Hash](chapter-0x33-spatial-hash.md): finding neighbors without checking every pair.
