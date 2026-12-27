# Lesson 0x01 - Shapes and Input

> **Before you start:** [Lesson 0x00 - Hello, Window](chapter-0x00-hello-window.md)
>
> **Goal:** learn raylib's 2D drawing primitives and read the keyboard and mouse, by moving a square around a window.
>
> **Files:** [`lessons/0x01-shapes-and-input/`](../lessons/0x01-shapes-and-input/)

Controls: `WASD` or the arrow keys move the square, `R` recenters it, the left
mouse button draws at the cursor, and `Esc` exits.

By the end you will be able to explain what a struct is, what `static` means,
what a cast is, what a compound literal is, how a boolean becomes a number, why
clamping matters, and how several `.c` files cooperate through headers.

## What you need

- Lesson `0x00` finished, so raylib is installed
- `clang-format` for the format check

## What this lesson adds

`0x00` drew one fixed line of text. Nothing changed, ever. This lesson adds
three things:

1. **State** - a player position that changes while the program runs.
2. **Input** - reading what the keyboard and mouse are doing right now.
3. **Shape drawing** - rectangles, circles, triangles and outlines.

It also splits the program into several **modules** instead of one file: each
module has a header describing what it offers and a `.c` file with how it does
it.

## New words

You will meet these in the code below; each is explained again where it appears.

| Word | Meaning |
| --- | --- |
| module | a `.c` file plus its matching `.h` header, one topic |
| header | a file ending in `.h` that declares what a module offers |
| declaration | a promise that a name exists, with its type |
| definition | the actual code or storage behind a name |
| struct | a group of related values stored together under one name |
| member | one field inside a struct, reached with a dot: `player.pos` |
| typedef | giving a type a new short name |
| static | at file scope: private to this file; at function scope: private to that function |
| cast | converting a value from one type to another: `(float)800` |
| compound literal | building an unnamed value on the spot: `(Vector2){10, 20}` |
| boolean | a value that is either true or false |
| float | a number with a fractional part, such as `6.5` |
| int | a whole number, such as `6` |
| clamp | forcing a value into a range |
| axis | the movement on one dimension, -1, 0 or 1 |
| immediate mode | draw calls that are redrawn from scratch every frame |

## The code

The program is split into modules from the start: `main` is bare, `game` owns
the loop and the player, `input` turns keys into numbers, `math2d` does geometry,
and `shape` draws.

```
src/
  main.c      <- entry point
  game.c      <- state, update and draw
  game.h
  input.c     <- keyboard axes and one-shot keys
  input.h
  math2d.c    <- 2D geometry helper
  math2d.h
  shape.c     <- drawing primitives
  shape.h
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
// src/game.c
#include "game.h"
#include "input.h"
#include "math2d.h"
#include "shape.h"
#include "raylib.h"

// Player square size in pixels.
#define PLAYER_SIZE 32.0f
// Player speed in pixels per frame.
#define PLAYER_SPEED 6.0f

/**
 * @brief Player state
 */
typedef struct {
  Vector2 pos; // Center in screen pixels.
} player_t;

// The player.
static player_t player;

/**
 * @brief Center the player on screen
 *
 * @param none
 * @return none
 */
static void player_reset(void) {
  player.pos = (Vector2){(float)SCREEN_W / 2.0f, (float)SCREEN_H / 2.0f};
}

/**
 * @brief Keep the player square inside the window
 *
 * @param none
 * @return none
 */
static void player_clamp(void) {
  Rectangle area = {0.0f, 0.0f, (float)SCREEN_W, (float)SCREEN_H};
  player.pos = math2d_clamp(player.pos, PLAYER_SIZE, area);
}

/**
 * @brief Move the player from this frame's input
 *
 * @param none
 * @return none
 */
static void update(void) {
  player.pos.x += input_x() * PLAYER_SPEED;
  player.pos.y += input_y() * PLAYER_SPEED;
  player_clamp();
  if (input_reset())
    player_reset();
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
  shape_scene();
  shape_player(player.pos, PLAYER_SIZE);
  shape_mouse(GetMousePosition(), IsMouseButtonDown(MOUSE_BUTTON_LEFT));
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x01: Shapes and Input");
  SetTargetFPS(60);
  player_reset();
  loop();
  CloseWindow();
  return 0;
}
```

```c
// src/math2d.h
#ifndef MATH2D_H
#define MATH2D_H

#include "raylib.h"

/**
 * @brief Clamp a point so a centered square stays inside a rectangle
 *
 * @param pos center of the square
 * @param size side of the square in pixels
 * @param area rectangle to stay inside
 * @return clamped center
 */
Vector2 math2d_clamp(Vector2 pos, float size, Rectangle area);

#endif // MATH2D_H
```

```c
// src/math2d.c
#include "math2d.h"
#include "raylib.h"
#include "raymath.h"

Vector2 math2d_clamp(Vector2 pos, float size, Rectangle area) {
  float half = size / 2.0f;
  float min_x = area.x + half, max_x = area.x + area.width - half;
  float min_y = area.y + half, max_y = area.y + area.height - half;
  return (Vector2){Clamp(pos.x, min_x, max_x), Clamp(pos.y, min_y, max_y)};
}
```

```c
// src/input.h
#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>

/**
 * @brief Horizontal movement axis for this frame
 *
 * @param none
 * @return -1 left, 1 right, 0 none
 */
float input_x(void);

/**
 * @brief Vertical movement axis for this frame
 *
 * @param none
 * @return -1 up, 1 down, 0 none
 */
float input_y(void);

/**
 * @brief Whether the reset key was pressed this frame
 *
 * @param none
 * @return true on R
 */
bool input_reset(void);

#endif // INPUT_H
```

```c
// src/input.c
#include "input.h"
#include "raylib.h"

float input_x(void) {
  float x = (float)(IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT));
  x -= (float)(IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT));
  return x;
}

float input_y(void) {
  float y = (float)(IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN));
  y -= (float)(IsKeyDown(KEY_W) || IsKeyDown(KEY_UP));
  return y;
}

bool input_reset(void) { return IsKeyPressed(KEY_R); }
```

```c
// src/shape.h
#ifndef SHAPE_H
#define SHAPE_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief Draw the static shape showcase
 *
 * @param none
 * @return none
 */
void shape_scene(void);

/**
 * @brief Draw the player square
 *
 * @param pos center in screen pixels
 * @param size side in pixels
 * @return none
 */
void shape_player(Vector2 pos, float size);

/**
 * @brief Draw the mouse marker
 *
 * @param pos mouse position in screen pixels
 * @param down true while the left button is held
 * @return none
 */
void shape_mouse(Vector2 pos, bool down);

#endif // SHAPE_H
```

```c
// src/shape.c
#include "shape.h"
#include "raylib.h"

void shape_scene(void) {
  DrawRectangle(40, 40, 120, 80, LIGHTGRAY);
  DrawRectangleLines(40, 40, 120, 80, DARKGRAY);
  DrawCircle(260, 80, 40.0f, ORANGE);
  DrawCircleLines(260, 80, 40.0f, DARKGRAY);
  DrawTriangle((Vector2){360, 40}, (Vector2){320, 120}, (Vector2){400, 120},
               SKYBLUE);
}

void shape_player(Vector2 pos, float size) {
  Rectangle r = {pos.x - size / 2.0f, pos.y - size / 2.0f, size, size};
  DrawRectangleRec(r, MAROON);
  DrawRectangleLinesEx(r, 2.0f, DARKGRAY);
}

void shape_mouse(Vector2 pos, bool down) {
  DrawCircleLines((int)pos.x, (int)pos.y, 12.0f, DARKGRAY);
  if (down)
    DrawCircle((int)pos.x, (int)pos.y, 6.0f, MAROON);
}
```

## Build and run

```sh
cd lessons/0x01-shapes-and-input
make run
```

Click inside the window to see the marker, move with the keys, and press `R` to
recenter.

## Line by line

### `main.c`: a bare entry point

```c
#include "game.h"

int main(void) { return game_run(); }
```

The operating system starts `main`, `main` starts the game, and the game's
return value becomes the exit status. Nothing else lives here.

### `game.h`: the interface

```c
#define SCREEN_W 800
#define SCREEN_H 450
int game_run(void);
```

Two macros for the window size and one prototype. The header is a menu: it
lists what other files may use and says nothing about how it works. `game.c`
keeps its helpers to itself.

A macro is text substitution done by the preprocessor, not a variable. `800`
takes no memory and cannot change at run time.

### `game.c`: includes

```c
#include "game.h"
#include "input.h"
#include "math2d.h"
#include "shape.h"
#include "raylib.h"
```

A file includes its own header first (so errors in it surface immediately),
then the headers whose functions it calls, then raylib. The compiler needs to
see a declaration of every function before it can check the call.

### `PLAYER_SIZE` and `PLAYER_SPEED`

```c
#define PLAYER_SIZE 32.0f
#define PLAYER_SPEED 6.0f
```

The `f` suffix matters in C: `6.0` is a `double` (a 64-bit floating-point
number) while `6.0f` is a `float` (32-bit). The structs from raylib store
`float`, so writing `f` avoids silent conversions and warnings.

The comment carries the unit. Speed is **pixels per frame**, not per second -
that distinction becomes the entire next lesson. A number without a unit is a
guess.

### `player_t`: the first struct

```c
typedef struct {
  Vector2 pos; // Center in screen pixels.
} player_t;
```

A **struct** groups related values into one object. This one has a single
member, `pos`, of type `Vector2` - raylib's pair of floats `{x, y}`.

```
player_t in memory (8 bytes):
+-------------+-------------+
| pos.x (4 B) | pos.y (4 B) |
+-------------+-------------+
```

`typedef` gives the struct a short name. Without it you would write
`struct {...} player;`; with it you write `player_t player;`. The `_t` suffix is
a C convention meaning "this is a type".

Later structs hold many members, and the layout is always declaration order,
one member after another, with padding to keep each member aligned.

### `static player_t player;`

`static` at file scope means **internal linkage**: the name is visible only
inside `game.c`. Other files cannot refer to `player`, and the linker never
exports it. It is like a private helper inside a class.

Storage duration: the variable exists for the whole run of the program and is
**zero-initialized** before `main` starts. A local variable inside a function
would instead live on the stack and disappear when the function returned.

### `player_reset`

```c
player.pos = (Vector2){(float)SCREEN_W / 2.0f, (float)SCREEN_H / 2.0f};
```

`(Vector2){...}` is a **compound literal**: it builds an unnamed `Vector2`
value on the spot and assigns it to `player.pos`.

`(float)SCREEN_W` is a **cast**: it converts the integer macro `800` into the
floating-point value `800.0`. `Vector2` stores floats, so the cast makes the
intent explicit. The result is `{400.0, 225.0}`, the center of the window.

Why divide by `2.0f` rather than `2`? Floating division keeps the fraction.
With an odd width, `801 / 2` as integers would be `400`, dropping the half
pixel; `801.0 / 2.0` is `400.5`.

### `player_clamp`

```c
Rectangle area = {0.0f, 0.0f, (float)SCREEN_W, (float)SCREEN_H};
player.pos = math2d_clamp(player.pos, PLAYER_SIZE, area);
```

`Rectangle` is raylib's struct `{x, y, width, height}`. The `area` covers the
whole window.

`math2d_clamp` takes the position, the square size and the area, and returns a
corrected position. `Vector2` is passed **by value**: the function receives a
copy of the two floats, not the original variable. The copy is modified inside
and the new value is returned and assigned back to `player.pos`.

### `update`: the heart of the lesson

```c
player.pos.x += input_x() * PLAYER_SPEED;
player.pos.y += input_y() * PLAYER_SPEED;
player_clamp();
if (input_reset())
  player_reset();
```

`+=` means "add to what is already there". The right side is computed first:
`input_x()` returns `-1`, `0` or `1`, multiplied by `6`. A held `D` adds
`6.0`; a held `A` subtracts `6.0`; holding both cancels out.

```
player.pos.x: 400.0    before
input_x():      1.0    D held
PLAYER_SPEED:   6.0
400.0 + 1.0*6.0 = 406.0 after
```

One frame, one step of 6 pixels. This is **frame-dependent** movement: on a
120 Hz display the loop runs twice as often, so the square moves twice as fast
as on a 60 Hz display. Lesson `0x02` fixes that by multiplying by elapsed time
instead.

After moving, `player_clamp()` pulls the square back inside the window, so it
can never leave. Then a reset key press recenters it.

### `draw`: one frame

```c
BeginDrawing();
ClearBackground(RAYWHITE);
shape_scene();
shape_player(player.pos, PLAYER_SIZE);
shape_mouse(GetMousePosition(), IsMouseButtonDown(MOUSE_BUTTON_LEFT));
EndDrawing();
```

`BeginDrawing` starts the frame and `EndDrawing` finishes it. In between, three
drawing functions paint into the frame:

- `shape_scene()` draws the static showcase.
- `shape_player(...)` draws the square at the player position.
- `shape_mouse(...)` draws the cursor marker.

`GetMousePosition()` returns the cursor as a `Vector2` in screen pixels with
`(0, 0)` at the top-left. `IsMouseButtonDown(MOUSE_BUTTON_LEFT)` is true while
the button is held.

### `loop` and `game_run`

`loop` is the game loop from `0x00`: while the window is open, update then
draw. `game_run` opens the window, sets the frame cap, resets the player, enters
the loop and cleans up.

## `math2d.c`: the geometry module

```c
float half = size / 2.0f;
float min_x = area.x + half, max_x = area.x + area.width - half;
float min_y = area.y + half, max_y = area.y + area.height - half;
return (Vector2){Clamp(pos.x, min_x, max_x), Clamp(pos.y, min_y, max_y)};
```

`pos` is the square's **center**, but the square has width. Its left edge is
`pos.x - half` and its right edge is `pos.x + half`. For the whole square to stay
inside, the center must stay between `half` and `area.width - half`.

With `area = {0, 0, 800, 450}` and `size = 32`: `half = 16`, `min_x = 16`,
`max_x = 784`, `min_y = 16`, `max_y = 434`.

`Clamp(v, min, max)` returns `min` if `v` is too small, `max` if it is too
large, and `v` otherwise:

| input | `Clamp(v, 16, 784)` |
| --- | --- |
| -100 | 16 |
| 400 | 400 |
| 10000 | 784 |

The function returns a new `Vector2`; it does not modify the caller's copy. That
is why `game.c` writes `player.pos = math2d_clamp(...)` - the result must be
assigned back.

Why a separate module? Because clamping is pure geometry: it knows nothing
about windows, keys or drawing. It has its own header, its own implementation,
and its own tests. Small modules with one job are easy to reason about and
reuse, which the next lessons will do.

## `input.c`: keys into numbers

```c
float x = (float)(IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT));
x -= (float)(IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT));
```

`IsKeyDown` returns a `bool` - `true` while the key is held, `false`
otherwise. `||` means logical or: the expression is true if either key is
held. Casting a boolean to `float` gives `1.0f` for true and `0.0f` for false.
The second line subtracts the opposite direction, producing an **axis** in
`{-1, 0, 1}`.

```
D held, A not:   1.0 - 0.0 =  1.0  -> move right
A held, D not:   0.0 - 1.0 = -1.0  -> move left
both held:       1.0 - 1.0 =  0.0  -> stay
```

`input_reset` uses `IsKeyPressed` instead. The difference is the whole key-state
idea:

| Function | True when |
| --- | --- |
| `IsKeyDown` | the key is held, every frame |
| `IsKeyPressed` | the key went down this frame, once |

For movement you want "held". For reset you want "once", otherwise holding `R`
would reset every frame.

## `shape.c`: drawing primitives

```c
DrawRectangle(40, 40, 120, 80, LIGHTGRAY);
DrawRectangleLines(40, 40, 120, 80, DARKGRAY);
DrawCircle(260, 80, 40.0f, ORANGE);
DrawCircleLines(260, 80, 40.0f, DARKGRAY);
DrawTriangle((Vector2){360, 40}, (Vector2){320, 120}, (Vector2){400, 120},
             SKYBLUE);
```

Each call is **immediate mode**: it adds geometry to the current frame, and
next frame everything is drawn again from scratch. Nothing is remembered.

The filled functions paint solid color; the `...Lines` variants draw only the
outline. Circles take `int` center coordinates and a `float` radius. Triangles
take three `Vector2` corners - each built with a compound literal.

```c
Rectangle r = {pos.x - size / 2.0f, pos.y - size / 2.0f, size, size};
DrawRectangleRec(r, MAROON);
DrawRectangleLinesEx(r, 2.0f, DARKGRAY);
```

`DrawRectangle` takes four integers; `DrawRectangleRec` takes a `Rectangle`
struct of floats. `DrawRectangleLinesEx` adds the thickness of the outline.

```c
DrawCircleLines((int)pos.x, (int)pos.y, 12.0f, DARKGRAY);
```

The cast to `int` is needed because that function takes integer coordinates.
The cast **truncates** toward zero: `12.9` becomes `12`, `-0.5` becomes `0`.

## Under the hood

- raylib batches 2D shapes as triangles in one vertex buffer. A rectangle is
  two triangles, a triangle is one, and a circle is a triangle fan whose
  segment count grows with radius. `EndDrawing` flushes the batch to the GPU.
- Keyboard state is refreshed by `PollInputEvents()` inside `EndDrawing`, so
  this frame's calls see the events that arrived during the previous frame.
- Each key has four states: down, pressed (down this frame), released (up this
  frame), up. `IsKeyDown` tests the first, `IsKeyPressed` the second.
- Coordinates grow right and down. Most shape functions take `int`;
  rectangles and vectors take `float`. Mixing them is the usual source of
  off-by-one surprises.
- `Vector2` and `Rectangle` are passed by value: two or four floats copied into
  the function. For small structs that is cheap and avoids aliasing bugs.
- Linkage: `player` and the helpers are `static` (internal); `game_run`,
  `input_x`, `math2d_clamp` and `shape_*` are external, so other object files
  can call them. Lesson `0x04` inspects this with `nm`.

## Experiments and common mistakes

- **Square sticks at the edge.** `Clamp` already prevents that. Without it the
  square would leave the window and never return.
- **Movement feels different on another monitor.** Frame-dependent speed. Fix
  it in `0x02`.
- **Diagonal movement is faster.** Both axes add speed, so a diagonal step is
  `sqrt(2)` times longer. Normalize the direction if that matters.
- **Reset repeats while held.** That happens if you use `IsKeyDown` instead of
  `IsKeyPressed`.
- **Mouse marker lags.** Input is polled at the end of each frame, so the marker
  shows the previous frame's position.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The square moves with `WASD` and with the arrow keys, and stops at all four edges.
- Holding `A` and `D` together keeps it still.
- `R` puts it back at the center, `(400, 225)`.
- `make test` finishes without an assertion message and without opening a window.

## Exercises

1. Change `PLAYER_SPEED` and `PLAYER_SIZE` and feel the difference.
2. Diagonal movement is faster than straight movement because both axes add up.
   Multiply by `0.7071f` when both axes are nonzero, and explain why that number
   is `1/sqrt(2)`.
3. Replace the player square with a filled circle.
4. Change the background color while a key is held.
5. Toggle the scene's colors on a left click.
6. Replace the clamp with wrap-around: exiting one side enters the other.
7. Draw a second shape that follows the mouse without clicking.
8. Make `R` reset and also print the player position with `TraceLog`.

## Answers

1. A larger `PLAYER_SIZE` also makes the clamp stop the center earlier, because `half` grows with it.
2. A step of `(1, 1)` has length `sqrt(1 + 1) = 1.4142`. Dividing by it is the same as multiplying by `1 / 1.4142 = 0.7071`, so the diagonal step has length 1 again.
3. Call `DrawCircleV(pos, size / 2.0f, MAROON)`. The clamp still fits, because the circle is as wide as the square.
4. Choose the color before clearing: `ClearBackground(IsKeyDown(KEY_SPACE) ? SKYBLUE : RAYWHITE)`.
5. Keep a `static bool` and flip it on `IsMouseButtonPressed`. With `IsMouseButtonDown` it would flip every frame while you hold the button.
6. If the left edge passes the right side, set `x` to `-half`; if the right edge passes the left side, set `x` to `SCREEN_W + half`. Do the same for `y`.
7. Draw it at `GetMousePosition()` without testing a button.
8. `TraceLog(LOG_INFO, "pos %.1f %.1f", player.pos.x, player.pos.y)` prints to the terminal.

## What you learned

- A module is a `.c` file with a header; the header declares, the `.c` defines.
- A struct groups related values; `typedef` names the type; `.` reaches a
  member.
- `static` at file scope makes a name private to that file.
- A cast converts between types; a compound literal builds a value on the spot.
- Booleans become `1.0` and `0.0` when cast to float, which turns key states
  into an axis.
- Clamping keeps a moving object inside a rectangle.
- Immediate-mode drawing repaints everything, every frame.

## Next

[Lesson 0x02 - Time and Motion](chapter-0x02-time-and-motion.md): why moving
by pixels per frame is wrong on a 120 Hz display, and how `GetFrameTime()` fixes
it.
