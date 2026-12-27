# Lesson 0x00 - Hello, Window

> **Before you start:** nothing. This is the first lesson.
>
> **Goal:** get a window on screen, draw one line of text inside it, and understand the loop that every game in this book is built on.
>
> **Files:** [`lessons/0x00-hello-window/`](../lessons/0x00-hello-window/)

By the end of this lesson you will be able to explain what a program is, what a
function is, what a pixel and a frame are, how source code becomes a running
application, and why a game is a loop.

## What you need

- macOS with the Xcode Command Line Tools, which provide `clang` and `make`
- raylib, installed with Homebrew

Check that both are present:

```sh
clang --version
brew --prefix raylib
```

`clang --version` prints the compiler version. `brew --prefix raylib` prints the
folder where raylib lives, something like `/opt/homebrew/opt/raylib`. If either
command fails, install the Xcode Command Line Tools (`xcode-select --install`)
or raylib (`brew install raylib`) first.

## What is a program?

A **program** is a list of instructions a computer executes. The computer does
not read English; it follows instructions encoded as numbers, called **machine
code**. Writing machine code by hand is slow and error-prone, so we write
**source code** - text in a language designed for humans - and let a program
called a **compiler** translate it.

```
source code (main.c, window.c)   <- written by us, readable
        |
        | compiler (clang)
        v
machine code (main.o, window.o)  <- numbers the CPU executes
        |
        | linker
        v
executable (hello-window)        <- one file the operating system can run
```

The compiler is one program; the **linker** is another that joins the pieces
into a single executable. You will meet both properly in Lesson `0x04`.

We are not writing everything ourselves. **raylib** is a library - a collection
of functions somebody else wrote - that knows how to open a window, draw text
and play sound on macOS, Windows and Linux. Our code calls raylib, and raylib
talks to the operating system. Libraries let us build on work that is already
done instead of starting from the metal.

## What is a function?

A **function** is a named block of instructions that does one job. You use a
function by **calling** it: writing its name followed by parentheses.

```c
window_run();
```

Some functions need information to do their job. Those values are **arguments**,
written inside the parentheses:

```c
InitWindow(800, 450, "title");
```

Here `InitWindow` receives three arguments: the width, the height and the title.

Some functions hand a result back to whoever called them. That result is the
**return value**, and the keyword `return` produces it:

```c
return 0;
```

The `0` travels back to the caller. If a function has nothing to hand back, its
return type is `void` - the C word for "nothing".

```
int  window_run(void);
^    ^          ^
|    |          +-- takes no arguments
|    +------------- function name
+------------------ returns an int (a whole number)
```

That single line is the whole vocabulary of this lesson's code.

## A window, a pixel, a frame

Your monitor is a grid of tiny colored squares called **pixels** - short for
"picture elements". Each pixel can be any color, and the image you see is the
collection of all of them. A window 800 pixels wide and 450 tall contains

```
800 * 450 = 360,000 pixels
```

A **window** is a rectangle of those pixels that the operating system, macOS,
sets aside for your program and lets it paint into. Your program does not own
the screen. It asks the system for a rectangle, the system grants it, and later
the system takes it away when the program closes it.

Positions inside the window are counted in pixels with two numbers, `(x, y)`.
The pair `(0, 0)` is the **top-left corner**. `x` grows to the right, and `y`
grows downward. This is like reading a page: column first, then row. It feels
backwards if you are used to graphs from math class, where `y` grows upward, but
screens have counted rows from the top since the days of text terminals, and
every graphics library follows that convention.

```
(0,0) -------------------- x grows right --->
  |
  |    one pixel is one tiny square
  |         v
  |      +---+
  |      |   |
  |      +---+
  |
  v
y grows down
```

A **frame** is one complete picture painted into the window. Games work like a
flipbook: draw a picture, show it, erase it, draw the next picture, show it, and
repeat. At 60 frames per second, each picture stays on screen for
1/60 second, about 16.7 milliseconds. Fast enough that your eye blends them into
motion.

**FPS** means frames per second - how many pictures were shown in the last
second. It is both a measure of smoothness and a budget: at 60 FPS you have
16.7 ms to compute and draw each frame.

## The code

The program is split the way every lesson in this book is: a bare `main`, a
header that declares the interface, and a `.c` file with the implementation.

```
src/
  main.c      <- entry point
  window.c    <- implementation
  window.h    <- interface
```

Every file follows the house style: a Doxygen file header, the MIT license
block, 2-space indentation, `snake_case` names, braces on the same line,
functions of at most 8 lines, no blank lines inside a function, and a `main`
that does almost nothing. The license text and file headers are shortened in
these listings; the full files are in `src/`.

```c
// src/main.c
/**
 * @file main.c
 * @brief Lesson 0x00 entry point
 * @author Kevin Thomas
 * @date 2026
 *
 * MIT License (see the source files for the full text)
 */

#include "window.h"

int main(void) { return window_run(); }
```

```c
// src/window.h
#ifndef WINDOW_H
#define WINDOW_H

// Window width in pixels.
#define WINDOW_WIDTH 800
// Window height in pixels.
#define WINDOW_HEIGHT 450

/**
 * @brief Open the window, run the game loop and close it
 *
 * @param none
 * @return 0 on success
 */
int window_run(void);

#endif // WINDOW_H
```

```c
// src/window.c
#include "window.h"
#include "raylib.h"

// Window title.
#define WINDOW_TITLE "kENGINE - Lesson 0x00: Hello, Window"

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw_frame(void) {
  BeginDrawing();
  ClearBackground(RAYWHITE);
  DrawText("Hello, kENGINE!", 320, 200, 24, DARKGRAY);
  EndDrawing();
}

int window_run(void) {
  InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, WINDOW_TITLE);
  SetTargetFPS(60);
  while (!WindowShouldClose())
    draw_frame();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x00-hello-window
make run
```

You should see an 800x450 window with a light background and the text
`Hello, kENGINE!`. Press `Esc` or click the red close button to exit.

What happened when you typed that:

1. `make` read the `Makefile` in this folder and found the recipe for `run`.
2. The recipe built the executable if needed: `clang` compiled each `.c` file
   into machine code, and the linker joined them with raylib.
3. The executable `hello-window` was started as a new process.
4. macOS created the window, and our loop painted into it until you closed it.

## Line by line

### `#include "window.h"`

Before your program is compiled, a program called the **preprocessor** reads
it. When it sees `#include`, it acts like a copy-and-paste machine: it finds the
named file and pastes its contents into your file at that spot. The compiler
then sees one bigger file.

Quotes mean "look for this file next to me first". Angle brackets, as in
`<math.h>`, mean "look in the system's libraries". `window.h` is ours, so it
gets quotes.

### `int main(void)`

`main` is the **entry point**. When the operating system starts your program,
it looks for a function with this exact name and calls it. `int` says that
`main` hands back a whole number when it finishes. `(void)` means "this
function takes no arguments".

```
int   main(void)
|     |    |
|     |    +-- no arguments
|     +------- the function's name
+------------- returns an integer
```

The number `main` returns is the **exit status**. The shell receives it: `0`
means success, anything else means something went wrong. That is why every
program you have ever run can report an error code.

### `return window_run();`

`window_run()` calls the function declared in `window.h` and defined in
`window.c`. Whatever number it returns is handed straight back out of `main` as
the exit status.

Evaluation order matters: the call happens first, its result is produced, and
only then does `return` send that result onward. `main` does one thing, and the
real work lives in a named function that can be reused and tested.

### The include guard

```c
#ifndef WINDOW_H
#define WINDOW_H
...
#endif // WINDOW_H
```

`#ifndef` means "if not defined". The first time this header is included,
`WINDOW_H` does not exist, so the preprocessor enters the block and defines it.
The second time the same header is included, `WINDOW_H` already exists, the
block is skipped, and its contents appear only once.

Without the guard, including the same header twice would paste its contents
twice, and things like type definitions would be defined twice - which the
compiler rejects with an error.

The name `WINDOW_H` is a convention: the file name, capitalized, with a dot
turned into an underscore. Do not name a constant `WINDOW_H` as well - the two
would fight, which is a mistake we have already hit in this book.

### `#define WINDOW_WIDTH 800`

`#define` is a preprocessor instruction, not a variable. It tells the
preprocessor: "wherever the word `WINDOW_WIDTH` appears later, replace it with
`800` before the compiler ever sees it". No memory is set aside, no type
exists, and it cannot be changed while the program runs.

Uppercase names are a convention that warns readers "this is a macro, not a
variable". 800 and 450 are the window's width and height in pixels.

`WINDOW_TITLE` in `window.c` uses the same mechanism to keep the title string in
one place.

### `int window_run(void);`

This is a **function declaration**, also called a **prototype**. It promises
the compiler: somewhere there is a function named `window_run`, it takes no
arguments, and it returns an `int`. The compiler needs that promise before it
can check the call in `main.c`.

A declaration ends with a semicolon and has no body. The body - the actual
code - lives in `window.c`. The header is the menu, the `.c` file is the
kitchen.

### `#include "window.h"` in `window.c`

A `.c` file includes its own header first. This is a self-check: if the header
has an error, it shows up right away, before any other header can hide it. Then
`raylib.h` is included, which declares all the raylib functions used below.

### `static void draw_frame(void)`

`static` at the top level of a file means "this name is private to this file".
Another `.c` file cannot call `draw_frame`, because the linker never sees its
name. It is like a helper inside a class marked private. The function returns
nothing (`void`) and takes nothing (`void`).

```
static void draw_frame(void)
|      |    |            |
|      |    |            +-- no arguments
|      |    +--------------- name
|      +-------------------- returns nothing
+--------------------------- private to this file
```

Its body is one frame, and the four calls are the frame's four steps:

1. `BeginDrawing()` - start a new picture.
2. `ClearBackground(RAYWHITE)` - paint every pixel in the window one color,
   erasing the previous picture.
3. `DrawText("Hello, kENGINE!", 320, 200, 24, DARKGRAY)` - write the text at
   position `(320, 200)` with font size 24.
4. `EndDrawing()` - finish the picture and show it.

### `int window_run(void)`

The public function. `InitWindow` creates the operating system window and the
graphics connection behind it. `SetTargetFPS(60)` asks for at most 60 frames
per second. Then the loop runs `draw_frame` until the user asks to quit.
`CloseWindow` releases everything.

### `InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, WINDOW_TITLE)`

Creates the window and the graphics context behind it. It must be called from
the main thread, and exactly once. The arguments are width, height and the
title shown in the title bar. The function name is long because it does a lot:
it talks to the operating system, reserves a rectangle on the desktop, and
prepares the GPU for drawing into it.

### `SetTargetFPS(60)`

Caps the loop at 60 frames per second. Without it, the loop would run as fast
as the CPU allows - thousands of times per second - drawing pictures nobody
can see, heating the machine and draining the battery. With the cap, raylib
measures how long a frame took and sleeps for the rest of the 16.7 ms budget.

The cap is a request, not a guarantee. If drawing a frame takes longer than
16.7 ms, the frame rate drops below 60. The measurement shown by `DrawFPS` is
reality; the cap is the goal.

### `while (!WindowShouldClose())`

`WindowShouldClose()` answers one question: has the user asked to close the
window? It returns `true` when they click the close button or press the
default exit key, `Esc`, and `false` otherwise.

The exclamation mark is **logical not**: it flips `true` to `false` and
`false` to `true`. So the loop reads: "while the user has NOT asked to close,
keep going". When the answer becomes `true`, `!true` is `false`, and the loop
stops.

`while (condition)` repeats its body while the condition is true. The body here
is the single call `draw_frame();` - no braces are needed for one statement.

**This is the game loop** - the heartbeat of every game you will ever write.

### `BeginDrawing()` and `EndDrawing()`

These two calls bracket one frame. `BeginDrawing()` prepares raylib's internal
drawing state. Everything you draw must sit between them.

`EndDrawing()` sends the finished picture to the screen, swaps it into view,
and reads the input events that arrived since the last frame. That last part is
easy to miss: the keyboard and mouse are checked during `EndDrawing`, so the
next loop iteration sees fresh input.

### `ClearBackground(RAYWHITE)`

Fills the whole window with one color. The buffer you draw into is reused from
frame to frame, so if you skip this call you see the previous frame's pixels
behind the new drawing - or garbage on the first frame. Erasing first is what
makes each frame independent.

### `DrawText(text, x, y, fontSize, color)`

Draws a string using raylib's built-in font. The five arguments are the text,
the `x` and `y` of its **top-left** corner in pixels, the font height, and the
color. Because `y` grows downward, `(320, 200)` is near the middle of an
800x450 window.

### `CloseWindow()` and `return 0`

`CloseWindow` destroys the window and frees what `InitWindow` created. Every
`InitWindow` deserves a `CloseWindow`. Then `window_run` returns `0`, meaning
success, and `main` passes that zero to the operating system.

## The game loop

The shape above generalizes to every game:

```
        +----------------------------------------+
        |                                        |
        v                                        |
   +---------+    +--------+    +--------+       |
   | input   | -> | update | -> | render | ------+
   +---------+    +--------+    +--------+
```

- **input**: what did the player do?
- **update**: move the world forward in time
- **render**: draw the world

Repeat forever, thousands of times per minute. Every frame the game asks what
the player pressed, changes the world accordingly, and draws the result. Pong,
DOOM and a modern shooter all fit inside this diagram.

```
frame 1: read keys -> move player 2px -> draw
frame 2: read keys -> move player 2px -> draw
frame 3: read keys -> open door    -> draw
...
```

In this lesson there is no `update` yet - the world never changes - so the loop
only handles input (inside `WindowShouldClose` and `EndDrawing`) and render
(`draw_frame`). Lesson `0x01` adds input you can use, and Lesson `0x02` adds
time-based update.

Why a loop and not one long program? Because the world must respond continuously:
every key press, every moved enemy and every new frame arrives as another turn
of the same cycle. A game is not a story told once; it is a machine that keeps
asking "what now?" until the player leaves.

## Under the hood

For readers who like to know what the C API is hiding, here is the chain of
layers from your code down to the glass:

1. Your code calls `InitWindow`.
2. raylib's `rcore_desktop.c` calls **GLFW**, a small C library for windows,
   input and OpenGL contexts.
3. GLFW talks to **AppKit/Cocoa**: it creates an `NSApplication`, an
   `NSWindow` and an `NSView`, and registers callbacks for keyboard, mouse and
   window events.
4. Cocoa talks to the **WindowServer**, the macOS process that owns the
   display, composites all windows and routes input. Under AppKit, the private
   SkyLight framework is the window server client library.
5. The GPU draws the pixels, and the WindowServer composites your window onto
   the screen.

On macOS, OpenGL is itself implemented on top of Metal. The layers stack, and
each one is replaceable: raylib could switch from GLFW to something else, and
your code would not change.

```
your main()
  -> window_run()
    -> InitWindow()
      -> glfwCreateWindow()
        -> [NSWindow alloc] ...
          -> WindowServer
```

Input flows the other way. The WindowServer sends events to your application,
GLFW's callbacks turn them into state, and raylib stores that state in globals
(`CORE.Input...`). `WindowShouldClose()` reads the state: was the close button
pressed, or was `KEY_ESCAPE` pressed? `IsKeyDown()` later reads the same state.

Double buffering is why you never see a half-drawn frame: you draw into a
hidden **back buffer**, and when the frame is complete the buffers swap, making
it visible in one step. Without that, you would see the picture being assembled
line by line, and it would flicker.

```
back buffer:  [ being drawn: text, shapes, ... ]   hidden
front buffer: [ previous complete frame       ]   on screen
                     |
                     | swap when the frame is complete
                     v
front buffer: [ new complete frame            ]   on screen
```

The window must live on the main thread because AppKit requires all user
interface work there. That is why the whole game loop sits inside `main`.

**Batching** explains another surprise. Talking to the GPU is slow, a little like
driving to the post office. You would not drive once per letter, so raylib does
not either: `DrawText` does not paint pixels. It writes the shape's corners into
a list in memory, called a **batch**, and the whole list is sent in one trip when
`EndDrawing` runs (or earlier, if the list fills up).

```
DrawText(...)        -> batch: [ H e l l o ]        nothing on screen yet
DrawRectangle(...)   -> batch: [ H e l l o, box ]   still nothing
EndDrawing()         -> batch sent to the GPU, painted, buffers swapped
```

`ClearBackground` is different: it erases the back buffer at once, without
waiting for the batch.

One more detail: `hello-window` is not one huge program. It links against
raylib as a **dynamic library** (`.dylib`), a separate file loaded when the
program starts by the system loader, `dyld`. The executable contains your code
and small stubs; raylib's code lives in its own file.

```
hello-window  (your code + stubs)
      |
      | dyld loads at startup
      v
libraylib.dylib  (raylib's machine code)
      |
      v
libSystem / AppKit / OpenGL / Metal
```

If you trace this with `lldb`, the call stack under `InitWindow` is a nice
read: your `main` -> raylib -> glfw -> AppKit -> WindowServer.

## Experiments and common mistakes

- **Blank window.** Check that `ClearBackground` and `DrawText` are between
  `BeginDrawing` and `EndDrawing`. Drawing outside that bracket has no promised
  result: it may land in this frame, the next one, or nowhere you expect.
- **Text off screen.** Coordinates are the top-left of the text. `(320, 200)`
  fits; `(3200, 200)` does not.
- **Window will not close.** If the loop never calls `WindowShouldClose`, the
  close button only sets a flag nobody reads.
- **Window flashes and exits.** `InitWindow` without a loop draws once and
  returns.
- **Nothing shows without `SetTargetFPS`.** It still shows; the loop merely runs
  far more often, burning CPU for frames nobody sees.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make run` opens an 800x450 window with `Hello, kENGINE!` on a light background.
- `Esc` and the red close button both end the program, and the terminal prompt comes back.
- Running `make` a second time without changing a file compiles nothing.
- You can point at the call that shows the finished frame: `EndDrawing`.

## Exercises

1. Change the title, the window size and the background color.
2. Move the text to the top-left corner and add `DrawFPS(10, 10)` to display the
   frame rate.
3. Remove `SetTargetFPS(60)` and watch CPU usage in Activity Monitor. Put it
   back.
4. Remove `ClearBackground` and move the text with a fixed offset every frame.
   What do you see, and why?
5. Replace the text color with `(Color){ 255, 0, 0, 128 }`. What does the fourth
   byte do?
6. Change `SetTargetFPS(60)` to `SetTargetFPS(10)`. Describe how the window
   feels and how the frame counter changes.
7. Draw the text *before* `BeginDrawing()`. Explain what happens using the
   batching idea from "Under the hood".
8. Draw a rectangle around the text with `DrawRectangleLines`, guessing the
   text's size, then adjust the rectangle until it fits.

## Answers

1. The title and size are the arguments of `InitWindow`; the background is the argument of `ClearBackground`.
2. Use `DrawText("Hello, kENGINE!", 0, 0, ...)`. The coordinates are the top-left corner of the text, so `(0, 0)` touches the corner of the window.
3. Without the cap the loop repeats as fast as it can, so CPU usage rises even though the picture looks the same.
4. The text leaves a smear: every old copy stays, because nothing erased it. Clearing is what makes each frame a fresh picture.
5. It is alpha, the opacity. 128 of 255 is about half, so the background shines through the red text.
6. A still picture looks the same. The difference is in reaction: the loop handles input 10 times a second, so closing the window can lag by up to 0.1 s.
7. The text normally still shows. `DrawText` only fills the batch, `ClearBackground` erases the back buffer but not the batch, and `EndDrawing` sends the batch afterwards. Do not rely on it.
8. `MeasureText(text, size)` gives the width without guessing. The height is about the font size.

## What you learned

- A program is source code translated by a compiler into machine code, joined
  by a linker into an executable.
- A function is a named block of instructions with optional arguments and an
  optional return value.
- A pixel is one colored square; a window is a rectangle of them; a frame is one
  picture; FPS is pictures per second.
- Coordinates start at the top-left, with `y` growing downward.
- A game is a loop: input, update, render, repeat.
- raylib hides the operating system; the operating system hides the
  WindowServer; the WindowServer hides the display.

## Next

[Lesson 0x01 - Shapes and Input](chapter-0x01-shapes-and-input.md): drawing
rectangles and circles, and making something move with the keyboard and mouse.
