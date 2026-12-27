# Lesson 0x04 - Modules and the Build

> **Before you start:** [Lesson 0x03 - Data](chapter-0x03-data.md)
>
> **Goal:** understand what actually happens when several `.c` and `.h` files become one executable, and what `static` means to the linker.
>
> **Files:** [`lessons/0x04-modules-and-the-build/`](../lessons/0x04-modules-and-the-build/)

Controls: `WASD` or arrows move the square, `R` resets the frame counter, `Esc`
exits.

By the end you will be able to explain what a translation unit is, how a header
differs from a source file, what the linker does, why a symbol can be
*external* or *non-external*, and why include guards do not stop duplicate
definitions across files.

## What you need

- Lesson `0x03` finished
- `clang-format` for the format check

## The big picture

The compiler never sees "the project". It sees **one file at a time**, plus
whatever that file includes.

```
main.c ----preprocess----> main.i ----compile----> main.o ----+
counter.c --------------> counter.i ------------> counter.o --+
math2d.c ---------------> math2d.i -------------> math2d.o ---+--> ld --> modules
shape.c ----------------> shape.i --------------> shape.o ----+      ^
input.c ----------------> input.i --------------> input.o ----+      |
                                                                    libraylib.dylib
```

Four stages, each with a job:

1. **Preprocessing** - handle `#include`, `#define`, `#ifdef`. Text in, text out.
2. **Compiling** - translate C into the CPU's machine code.
3. **Assembling** - turn that machine code into an **object file** with a symbol
   table. (The compiler driver does this for you.)
4. **Linking** - join the object files and libraries into one executable.

The output of stage 1 is a **translation unit** (TU): one `.c` file with all its
includes pasted in and all macros expanded. The output of stage 2 and 3 is an
**object file** (`.o`). The output of stage 4 is the executable.

## Declarations versus definitions

Two words that everyone mixes up:

- A **declaration** says a name exists and what its type is:
  `int counter_value(void);`. It promises, reserves no storage, and has no
  body.
- A **definition** creates it: a function with a body, or a variable that
  occupies memory.

```
declaration:  int counter_value(void);      <- "trust me, it exists"
definition:   int counter_value(void) {      <- "here it is"
                return count;
              }
```

Every definition is also a declaration. The reverse is not true.

Headers hold declarations. `.c` files hold definitions. The linker complains
when a *needed* name has no definition, or when a name has *two* definitions.

## Linkage

**Linkage** decides which object files may refer to a name.

| Linkage | How | Who can use it |
| --- | --- | --- |
| External | default, or `extern` | every object file in the program |
| Internal | `static` at file scope | only the translation unit that defines it |
| None | local variables | only the block they live in |

In `counter.c`:

```c
static int count;          // internal: private to counter.c
void counter_reset(void);  // external: callable everywhere
```

This is encapsulation in C. The variable is hidden, and the three functions are
the only door to it.

## New words

| Word | Meaning |
| --- | --- |
| translation unit | one `.c` after preprocessing, with all includes pasted in |
| object file | compiled machine code plus a symbol table and relocations |
| linker | the program that joins objects and libraries into an executable |
| symbol | a name in the object file, such as `_counter_add` |
| external symbol | visible to every object file |
| non-external symbol | visible only inside its own object file |
| linkage | the visibility rule for a name |
| static library | an archive of object files, searched by the linker |
| dynamic library | a separate `.dylib` loaded at run time |
| `dyld` | the macOS loader that maps libraries into memory |
| relocation | a placeholder the linker must fill with a final address |
| Mach-O | the macOS executable and object file format |

## The code

```
src/
  main.c      <- entry point
  game.c      <- window, loop and player
  game.h
  counter.c   <- module with private state
  counter.h
  math2d.c    <- 2D geometry helper, reused from 0x01
  math2d.h
  input.c     <- keyboard axes and reset key
  input.h
  shape.c     <- square and HUD drawing
  shape.h
tests/
  counter_test.c <- the counter's public behavior
  math2d_test.c  <- the clamp's corner cases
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
// src/counter.h
#ifndef COUNTER_H
#define COUNTER_H

/**
 * @brief Clear the counter
 *
 * @param none
 * @return none
 */
void counter_reset(void);

/**
 * @brief Add to the counter
 *
 * @param n amount
 * @return none
 */
void counter_add(int n);

/**
 * @brief Current counter value
 *
 * @param none
 * @return count
 */
int counter_value(void);

#endif // COUNTER_H
```

```c
// src/counter.c
#include "counter.h"

// Private state: no other file can name it.
static int count;

void counter_reset(void) { count = 0; }

void counter_add(int n) { count += n; }

int counter_value(void) { return count; }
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

/**
 * @brief Draw one outlined square
 *
 * @param pos center in screen pixels
 * @param size side in pixels
 * @param color fill color
 * @return none
 */
void shape_square(Vector2 pos, float size, Color color);

/**
 * @brief Draw the frame counter and the key hint
 *
 * @param frames counted frames
 * @param y top of the hint line in screen pixels
 * @return none
 */
void shape_hud(int frames, int y);

#endif // SHAPE_H
```

```c
// src/shape.c
#include "shape.h"
#include "raylib.h"

void shape_square(Vector2 pos, float size, Color color) {
  Rectangle r = {pos.x - size / 2.0f, pos.y - size / 2.0f, size, size};
  DrawRectangleRec(r, color);
  DrawRectangleLinesEx(r, 2.0f, DARKGRAY);
}

void shape_hud(int frames, int y) {
  DrawText(TextFormat("frames: %d", frames), 10, 10, 20, DARKGRAY);
  DrawText("WASD/arrows move, R resets", 10, y, 16, GRAY);
}
```

```c
// src/game.c
#include "game.h"
#include "counter.h"
#include "input.h"
#include "math2d.h"
#include "shape.h"
#include "raylib.h"

// Player square size in pixels.
#define PLAYER_SIZE 32.0f
// Player speed in pixels per second.
#define PLAYER_SPEED 360.0f

// Player center in screen pixels.
static Vector2 player;

/**
 * @brief Center the player and clear the counter
 *
 * @param none
 * @return none
 */
static void reset(void) {
  player = (Vector2){(float)SCREEN_W / 2.0f, (float)SCREEN_H / 2.0f};
  counter_reset();
}

/**
 * @brief Keep the player square inside the window
 *
 * @param none
 * @return none
 */
static void player_clamp(void) {
  Rectangle area = {0.0f, 0.0f, (float)SCREEN_W, (float)SCREEN_H};
  player = math2d_clamp(player, PLAYER_SIZE, area);
}

/**
 * @brief Move the player and count this frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float step = PLAYER_SPEED * GetFrameTime();
  player.x += input_x() * step, player.y += input_y() * step;
  player_clamp();
  counter_add(1);
  if (input_reset())
    reset();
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
  shape_square(player, PLAYER_SIZE, MAROON);
  shape_hud(counter_value(), SCREEN_H - 24);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x04: Modules");
  SetTargetFPS(60);
  reset();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x04-modules-and-the-build
make run
```

## What the build actually does

The Makefile shows one `clang` command, but the driver runs several programs for
you. You can stop after any step.

Preprocess and look at what `counter.c` really is:

```sh
clang -E -I$(brew --prefix raylib)/include -Isrc src/counter.c | tail -30
```

The `counter.h` text appears inside the result, and every comment is gone.

Compile only, then inspect the object file's symbol table:

```sh
clang -std=c11 -O2 -c src/counter.c -o /tmp/counter.o
nm -m /tmp/counter.o
```

```
0000000000000090 (__DATA,__bss) non-external _count
000000000000000c (__TEXT,__text) external _counter_add
0000000000000000 (__TEXT,__text) external _counter_reset
0000000000000020 (__TEXT,__text) external _counter_value
```

That is the whole module contract in one screen:

- `_counter_reset`, `_counter_add` and `_counter_value` are **external**: other
  object files may call them.
- `_count` is **non-external**: only this object file can name it. `static` did
  that.

Now the linked executable:

```sh
nm -m modules | grep -E 'counter|count'
```

```
0000000100008000 (__DATA,__bss) non-external _count
0000000100000554 (__TEXT,__text) external _counter_add
0000000100000548 (__TEXT,__text) external _counter_reset
0000000100000568 (__TEXT,__text) external _counter_value
```

Same names, same visibility. Addresses differ per build - do not expect these
exact numbers.

And the names that are still missing:

```sh
nm -u modules | grep -E 'InitWindow|BeginDrawing|WindowShouldClose'
```

```
_BeginDrawing
_InitWindow
_WindowShouldClose
```

`nm -u` lists only the **undefined** names: the linker left them for load time.
Plain `nm modules` marks the same names with the letter `U`. `dyld` finds
them in `libraylib.dylib` when the program starts:

```
$ otool -L modules
modules:
	/opt/homebrew/opt/raylib/lib/libraylib.620.dylib
	/usr/lib/libSystem.B.dylib
```

That is the difference between static linking (resolved now, inside the file)
and dynamic linking (resolved when it runs).

The leading underscore is a Mach-O convention: every C symbol becomes `_name`.

## Line by line

### `main.c`: the smallest TU

```c
#include "game.h"
int main(void) { return game_run(); }
```

This TU knows nothing about raylib, counters or shapes. It includes one header,
calls one function, and returns. The linker will bring the pieces together.

### `counter.h`: the contract

It declares three functions and nothing else. Notice what is *not* here: the
variable `count`. Callers do not need it and must not touch it. A header is a
promise about behavior, not a description of storage.

### `counter.c`: private state

```c
static int count;
```

**Internal linkage**: the name exists only inside this translation unit.
`counter_reset`, `counter_add` and `counter_value` have **external linkage** by
default, so other files can call them.

The three functions are the only door to the variable. Any invariant you need
("the count is never negative", later "the counter is locked") is enforced
there. This is encapsulation in C, without classes.

```c
void counter_add(int n) { count += n; }
```

`count` is reached directly because the function lives in the same file. A
caller in another file could not write `count`, even if it tried: the name is
not in its symbol table.

### `math2d.c/.h`: a module travels

The clamp module is copied unchanged from Lesson `0x01`. That is the point of a
module: its header is the contract, its `.c` is the implementation, and moving
it between programs needs no edits. `game.c` passes the window as a
`Rectangle`; `math2d` never includes `game.h`.

### `shape.c/.h`: a one-way dependency

`shape_hud(int frames, int y)` takes the `y` coordinate as an argument instead
of reading `SCREEN_H`. Why? Because then `shape.c` does not need `game.h`. The
dependency arrow points from `game` to `shape`, never back. One-way arrows keep
modules independent.

### `input.c/.h`

The same input module as `0x01`: `IsKeyDown` for held movement,
`IsKeyPressed` for the one-shot reset.

### `game.c`: a consumer

```c
#include "game.h"
#include "counter.h"
#include "input.h"
#include "math2d.h"
#include "shape.h"
#include "raylib.h"
```

Five project headers, each pasted in by the preprocessor. `game.c` uses their
declarations and has no idea how any of them are implemented. It calls:

- `input_x` / `input_y` for movement, `input_reset` for the reset key
- `math2d_clamp` to stay inside the window
- `counter_add` / `counter_value` for the frame counter
- `shape_square` / `shape_hud` to draw

```c
float step = PLAYER_SPEED * GetFrameTime();
player.x += input_x() * step, player.y += input_y() * step;
```

`step` is this frame's distance, the rule from `0x02`: 360 pixels per second
times 1/60 second is 6 pixels.

`player` is `static` and lives in `game.c`; `input_x` is external and lives in
`input.c`. The call is resolved by the linker, not by the compiler.

### The Makefile

```make
SRC := $(wildcard src/*.c)
HEADERS := $(wildcard src/*.h)
$(BIN): $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) $(INCLUDES) $(SRC) -o $(BIN) $(LDFLAGS)
```

`wildcard` expands to every `.c` file, so adding a module needs no Makefile edit.
The executable depends on the sources *and* the headers: changing any header
rebuilds everything, which is correct because a header can change every TU that
includes it.

## Linkage in detail

### Include guards do not prevent duplicate definitions

A guard stops a header from being pasted twice into **one** translation unit.
Each TU is preprocessed separately, so a header with a definition is pasted once
into *every* TU that includes it:

```
main.c  --include-->  counter.h  --> one definition
game.c  --include-->  counter.h  --> another definition
                                    |
                                    v
                           linker: duplicate symbol
```

That is why headers hold `int counter_value(void);` (a declaration) and never
`int count;` (a definition).

Historical detail: C calls `int count;` at file scope a *tentative definition*.
Old compilers merged several of them into one ("common symbol"), so the mistake
went unnoticed. Modern clang defaults to `-fno-common` and reports the duplicate.

### `static` in a header is a different trap

```c
static int count;   // in a header
```

gives **every TU its own copy**. `counter_add` in one file would update a
different `count` than `counter_value` in another. The program compiles and
misbehaves. Internal linkage is for implementation files, not shared state.

### `extern` declares without defining

```c
extern int count;   // "count exists somewhere"
```

in a header, plus one definition in one `.c`, works. It also exposes the state
to every file, which undoes the encapsulation. Use it when you truly share a
global, not as a convenience.

## Under the hood

- An object file on macOS is **Mach-O**. It has sections: `__TEXT,__text` for
  code, `__DATA,__data` for initialized variables, `__DATA,__bss` for
  zero-initialized ones, a symbol table, and relocation entries for addresses
  the linker must fix.
- `__bss` is special: `static int count;` starts as zero and occupies no space
  in the file, only in memory at run time.
- `nm` letters: `T` external text, `t` internal text, `U` undefined, `D`
  external data, `d` internal data, `b` internal bss.
- **Two-phase linking.** The linker resolves what it can inside the executable
  (your `_main`, `_counter_add`) and records the rest as undefined imports.
  At launch, `dyld` maps `libraylib.dylib` and patches those addresses - lazy
  binding may wait until the first call.
- A **static library** (`.a`) is an archive of object files with an index. The
  linker pulls out only the members that resolve undefined symbols.
- A **dynamic library** (`.dylib`) is shared by every process using it. That is
  why raylib is 1.3 MB on disk and your executable is 34 KB.
- `clang -c` stops after the object file. `clang -E` stops after preprocessing.
  `clang -S` emits assembly text. Knowing the stops is how you inspect a build.

## Testing

`make test` runs two headless suites:

- `counter_test`: reset, add, negative amounts, persistence
- `math2d_test`: center, both corners, an exact edge

They link the real modules, not the game, so they need no window. The clamp
tests matter because `game.c` trusts `math2d_clamp` to keep the player inside;
if it breaks, the game silently lets the square escape.

## Experiments and common mistakes

- **`undefined symbol: _foo`** - a function is declared and called but never
  defined, or its `.c` is not in the build.
- **`duplicate symbol _foo`** - a definition in a header, or the same `.c`
  compiled twice.
- **Changes to a header do not rebuild** - the header is missing from the
  target's prerequisites.
- **A module cannot see another's function** - the header was not included, or
  the function is `static`.
- **`static` state seems shared but is not** - each TU has its own copy when it
  is defined in a header.
- **The program links but crashes at startup** - a dylib is missing; `dyld`
  reports it before `main` runs.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `clang -std=c11 -c src/counter.c -o /tmp/counter.o` and then `nm /tmp/counter.o` shows the functions with a capital `T` and `count` with a small letter.
- `make test` runs both test programs without an assertion message.
- Holding `D` for one second moves the square about 360 pixels, whatever the frame rate.

## Exercises

1. Run `nm` on every object file and match each symbol to its source file.
2. Add `extern int count;` to `counter.h` and use it from `game.c`. Then define
   a second `int count;` in another `.c` file and read the linker error. Remove
   both changes.
3. Move the definition of `counter_reset` into `counter.h`. Build and explain
   the duplicate symbol.
4. Create `counter2.c/.h` with its own `static int count` and prove both
   counters keep separate values from `game.c`.
5. Rewrite the Makefile to compile each `.c` into a `.o` first, then link. Touch
   one source and observe that only its object is rebuilt.
6. Run `clang -E` on `game.c` and find where `counter.h` was pasted.
7. Compare `otool -L modules` with `nm -u modules`. Which library provides the
   undefined drawing symbols?
8. Break `math2d_clamp` on purpose and confirm `make test` fails.

## Answers

1. A capital `T` is a function defined here, `U` is one that is needed from elsewhere. Every `U` must be a `T` in another object or come from a library.
2. `count` must lose its `static` first, otherwise the compiler reports that a static declaration follows a non-static one. With a second definition the linker reports `duplicate symbol '_count'`.
3. The first error is from the compiler: `count` is unknown in `game.c`, because it is private to `counter.c`. Try it with an empty body instead and you reach the linker's `duplicate symbol`: both files now contain the function. Include guards do not help, since they work per translation unit.
4. Give the second module other function names, such as `counter2_add`. Each `static int count` is a separate variable in a separate file.
5. Use a pattern rule `build/%.o: src/%.c` and link the objects. After `touch src/input.c`, only `input.o` is compiled again, followed by the link.
6. Search the output for `counter_add`. The prototypes stand where the `#include` line was, and lines starting with `#` name the original file.
7. `libraylib`. `nm -u` lists names such as `_DrawText`; `otool -L` lists the libraries that may provide them.
8. Swap two arguments of a `Clamp` call. The test stops with the file, the line and the condition that failed.

## What you learned

- A translation unit is one `.c` after preprocessing; each is compiled alone.
- Headers declare, `.c` files define.
- Linkage: external by default, internal with `static`, none for locals.
- Object files carry symbol tables; the linker resolves them and leaves dylib symbols to `dyld`.
- Include guards work within a TU, not across TUs.
- Private state behind a module's functions is encapsulation in C.
- Reusing a tested module across lessons costs nothing.

## Next

[Lesson 0x05 - Debugging with lldb](chapter-0x05-debugging-with-lldb.md): breakpoints,
inspecting memory and walking a call stack.
