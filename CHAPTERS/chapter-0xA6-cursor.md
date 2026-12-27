# Lesson 0xA6 - Cursor

> **Before you start:** [Lesson 0xA5 - Icon](chapter-0xA5-icon.md)
>
> **Goal:** your own mouse pointer. An arrow from Aseprite follows the mouse, and one of its pixels, the hotspot, is the one that points. It reaches every pixel of the window, the corners included.
>
> **Files:** [`lessons/0xA6-cursor/`](../lessons/0xA6-cursor/)

Controls: move the mouse, left button leaves a dot, `Esc` quit.

By the end you will be able to explain what a hotspot is, why the image is drawn to the left of and above the position, why the position is limited and not the image, and how to hide the pointer of the system.

## What you need

- Lesson `0xA5` (icon) finished
- `clang-format` for the format check

## Which pixel points?

A cursor is a picture of 32 x 32 pixels, but a click hits one single pixel. With an arrow that is the tip. With a crosshair it is the middle. This pixel is called the **hotspot**.

The tip of our arrow is at (2, 2) in the picture. The corner (0, 0) is empty.

## Position minus hotspot

The mouse is at (50, 60). Where must the picture be drawn, so that the *tip* lies on that spot? Think of a stamp with an arrow printed in it: to place the tip, you put the edge of the stamp a little further left and up.

```
left = 50 - 2 = 48
top  = 60 - 2 = 58
```

```c
int cursor_left(const cursor_t *c) { return c->x - c->hot_x; }

int cursor_top(const cursor_t *c) { return c->y - c->hot_y; }
```

An earlier version drew the picture *at* the mouse position and marked the hotspot 2 pixels further. Everything you clicked was off by those 2 pixels. With a crosshair of 32 pixels the error would be 16.

## The whole screen must be reachable

The position is kept in the window. But which position? The pointed one:

```c
void cursor_clamp(cursor_t *c, int screen_w, int screen_h) {
  c->x = clamp_axis(c->x, 0, screen_w - 1);
  c->y = clamp_axis(c->y, 0, screen_h - 1);
}
```

In a window 100 pixels wide the columns are 0 to 99, so the last allowed x is 99. The body of the arrow then hangs out of the window on the right; only its tip is visible. That is right, and every system does it this way.

If you kept the whole *picture* inside instead, x would stop at `100 - 32 = 68`. The last 31 columns could never be clicked, and a button in the corner would be dead.

| mouse at | clamped position | picture drawn at |
| --- | --- | --- |
| (50, 60) | (50, 60) | (48, 58) |
| (1000, 1000) | (99, 99) | (97, 97) |
| (-5, -5) | (0, 0) | (-2, -2) |

A negative place is no problem: raylib draws the part that is visible.

## New words

| Word | Meaning |
| --- | --- |
| cursor | the picture that shows where the mouse points |
| hotspot | the one pixel of the picture that points |
| offset | a difference between two positions |
| clamp | force a value into a range |
| system cursor | the pointer that the operating system draws |

## The code

```
assets/
  kengine.gpl     <- the palette from 0xA0
  pix.lua         <- drawing helpers from 0xA1
  cursor.lua      <- draws the arrow
  cursor.aseprite <- the drawing
  cursor.png      <- what the game loads
src/
  main.c          <- entry point
  game.c          <- mouse, dots, drawing
  game.h
  cursor.c        <- position, hotspot, limits
  cursor.h
tests/
  cursor_test.c   <- hotspot, corners, bad sizes, the image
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
// src/cursor.h
#ifndef CURSOR_H
#define CURSOR_H

/**
 * @brief Cursor state: where it points and how its image lies around that point
 */
typedef struct {
  int x;     // Pointed position x.
  int y;     // Pointed position y.
  int hot_x; // Pointing pixel inside the image, x.
  int hot_y; // Pointing pixel inside the image, y.
  int w;     // Image width.
  int h;     // Image height.
} cursor_t;

/**
 * @brief Set up a cursor pointing at (0, 0)
 *
 * @param c cursor
 * @param w image width
 * @param h image height
 * @param hot_x hotspot x, kept inside the image
 * @param hot_y hotspot y, kept inside the image
 * @return none
 */
void cursor_init(cursor_t *c, int w, int h, int hot_x, int hot_y);

/**
 * @brief Point somewhere
 *
 * @param c cursor
 * @param x screen x
 * @param y screen y
 * @return none
 */
void cursor_move(cursor_t *c, int x, int y);

/**
 * @brief Keep the pointed position on the screen
 *
 * @param c cursor
 * @param screen_w screen width
 * @param screen_h screen height
 * @return none
 */
void cursor_clamp(cursor_t *c, int screen_w, int screen_h);

/**
 * @brief Pointed position x
 *
 * @param c cursor
 * @return screen x
 */
int cursor_x(const cursor_t *c);

/**
 * @brief Pointed position y
 *
 * @param c cursor
 * @return screen y
 */
int cursor_y(const cursor_t *c);

/**
 * @brief Left edge of the image
 *
 * @param c cursor
 * @return screen x to draw at
 */
int cursor_left(const cursor_t *c);

/**
 * @brief Top edge of the image
 *
 * @param c cursor
 * @return screen y to draw at
 */
int cursor_top(const cursor_t *c);

#endif // CURSOR_H
```

```c
// src/cursor.c
#include "cursor.h"

/**
 * @brief Keep a value in a range
 *
 * @param v value
 * @param lo lowest
 * @param hi highest
 * @return v, lo or hi
 */
static int clamp_axis(int v, int lo, int hi) {
  if (v > hi)
    v = hi;
  return v < lo ? lo : v;
}

void cursor_init(cursor_t *c, int w, int h, int hot_x, int hot_y) {
  c->x = 0, c->y = 0;
  c->w = w > 0 ? w : 1;
  c->h = h > 0 ? h : 1;
  c->hot_x = clamp_axis(hot_x, 0, c->w - 1);
  c->hot_y = clamp_axis(hot_y, 0, c->h - 1);
}

void cursor_move(cursor_t *c, int x, int y) {
  c->x = x;
  c->y = y;
}

void cursor_clamp(cursor_t *c, int screen_w, int screen_h) {
  c->x = clamp_axis(c->x, 0, screen_w - 1);
  c->y = clamp_axis(c->y, 0, screen_h - 1);
}

int cursor_x(const cursor_t *c) { return c->x; }

int cursor_y(const cursor_t *c) { return c->y; }

int cursor_left(const cursor_t *c) { return c->x - c->hot_x; }

int cursor_top(const cursor_t *c) { return c->y - c->hot_y; }
```

```c
// src/game.c
#include "cursor.h"
#include "game.h"
#include "raylib.h"

// Most dots kept on the screen.
#define DOTS 64

// The cursor and its image.
static cursor_t c;
static Texture2D tex;
// Places that were clicked, the oldest replaced first.
static Vector2 dots[DOTS];
static int clicks;

/**
 * @brief Follow the mouse and remember clicks
 *
 * @param none
 * @return none
 */
static void update(void) {
  Vector2 m = GetMousePosition();
  cursor_move(&c, (int)m.x, (int)m.y);
  cursor_clamp(&c, SCREEN_W, SCREEN_H);
  if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    dots[clicks++ % DOTS] = (Vector2){(float)cursor_x(&c), (float)cursor_y(&c)};
}

/**
 * @brief Draw a dot at every remembered click
 *
 * @param none
 * @return none
 */
static void draw_dots(void) {
  for (int i = 0; i < DOTS && i < clicks; ++i)
    DrawCircleV(dots[i], 3.0f, MAROON);
}

/**
 * @brief Draw the arrow so that its hotspot lies on the pointed pixel
 *
 * @param none
 * @return none
 */
static void draw_cursor(void) {
  DrawTexture(tex, cursor_left(&c), cursor_top(&c), WHITE);
}

/**
 * @brief Draw one frame, the cursor on top of everything
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(RAYWHITE);
  DrawText("Cursor", 320, 40, 36, MAROON);
  DrawText(TextFormat("pointing at %d, %d", c.x, c.y), 20, 380, 20, DARKGRAY);
  draw_dots(), draw_cursor();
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
 * @brief Load the arrow and hide the system cursor
 *
 * @param none
 * @return none
 */
static void init_cursor(void) {
  tex = LoadTexture("assets/cursor.png");
  cursor_init(&c, tex.width, tex.height, 2, 2);
  HideCursor();
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xA6: Cursor");
  init_cursor();
  SetTargetFPS(60);
  loop();
  UnloadTexture(tex), CloseWindow();
  return 0;
}
```

The art is finished and lies in `assets/`, so you do not need Aseprite to run the lesson. With Aseprite installed, `make art` draws it again:

```sh
make art
```

`-b` means batch: Aseprite works without opening a window. On another system give the path yourself: `make art ASEPRITE=aseprite`.

## Build and run

```sh
cd lessons/0xA6-cursor
make run
```

A golden arrow replaces the normal pointer. Click: the dot appears exactly under the tip. Move into all four corners and read the position at the bottom: 0, 0 at the top left and 799, 449 at the bottom right.

## Line by line

### `clamp_axis`

First the upper limit, then the lower one. The order decides what happens in a window of width 0: the upper limit is then -1, and the last line lifts the result to 0.

### `cursor_init`

A picture has at least one pixel. The hotspot is kept inside the picture: 9 in an 8-pixel picture becomes 7, the last column.

### `cursor_move` and `cursor_clamp`

Two steps, called one after the other. The first takes any position, the second makes it a legal one.

### `cursor_x`, `cursor_y`, `cursor_left`, `cursor_top`

The first two answer "where does it point?": use them for clicks. The other two answer "where is it drawn?": use them for drawing and for nothing else.

### `update`

Reads the mouse, moves, clamps. On a click it stores the pointed position. `clicks++ % 64` runs through the array in a circle, so the 65th dot replaces the first one.

### `draw`

The cursor comes last, or a dot would cover it.

### `init_cursor`

Loads the arrow, reads its size from the texture, and calls `HideCursor`. Otherwise two pointers would be visible.

## Under the hood

- **One frame late.** The system draws its own pointer directly; ours appears with the next frame, up to 17 milliseconds later at 60 frames per second. Many games use the system pointer in menus for that reason.
- **A real system cursor.** Raylib offers ready shapes with `SetMouseCursor(MOUSE_CURSOR_CROSSHAIR)`. A picture of your own as system cursor needs GLFW directly.
- **In a first-person game** the pointer is caught: `DisableCursor` hides it and reports only movement. The arrow is needed for menus.
- **Whole pixels.** The position is stored as `int`. Half a pixel would blur the arrow.
- **Outside the window.** The mouse reports positions beyond the edge while a button is held. The clamp catches them.

## Testing

`make test` runs `tests/cursor_test.c` with the 32 x 32 arrow in a window of 100 x 100:

- pointing at (50, 60) draws at (48, 58)
- the far corner is 99, 99 and the near one 0, 0, where the picture starts at -2, -2
- a picture of size 0 becomes one pixel, and a hotspot outside is moved inside
- in the real PNG, pixel (2, 2) is solid and pixel (1, 1) is empty

## Common mistakes

- **Drawing at the mouse position.** The arrow points beside the target.
- **Adding the hotspot instead of subtracting it.** The error doubles.
- **Keeping the whole picture on the screen.** The right and the lower edge cannot be reached.
- **Using `cursor_left` for clicks.** That is where the picture starts, not where it points.
- **Forgetting `HideCursor`.** Two pointers follow each other.
- **`screen_w` as the last column.** Columns are counted from 0; the last is `screen_w - 1`.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Every dot appears exactly under the tip.
- In the lower right corner the position is 799, 449.
- Change the hotspot in `init_cursor` to 16, 16: the dots appear in the body of the arrow. Change it back.
- `make test` prints no assertion message.

## Exercises

1. Compute the place of a crosshair.
2. Draw a crosshair.
3. Change the cursor over a button.
4. Press effect.
5. Leave a trail.
6. Control it with the keyboard.
7. Scale for a large screen.
8. Test every pixel of the window.

## Answers

1. 32 x 32 with the hotspot (16, 16), mouse at (400, 225): it is drawn at (384, 209).
2. Two thin rectangles in `cursor.lua`, and the hotspot (16, 16) in `init_cursor`.
3. Two textures, and the choice with `CheckCollisionPointRec`. Each needs its own hotspot.
4. While the button is down, draw the picture with `DrawTextureEx` at a scale of 0.9. Multiply the hotspot by 0.9, too, or the tip moves.
5. Store the last ten positions and draw the arrow there with `Fade(WHITE, i / 10.0f)`.
6. Add to a `Vector2` position 300 pixels per second in the direction of the arrow keys, then move and clamp as before.
7. Draw with a whole number `k` and use `x - hot_x * k`.
8. Loop over 100 x 100 positions and check that the pointed position equals the wanted one and `left + 2 == x`.

## What you learned

- One pixel of a cursor points: the hotspot.
- The picture is drawn at the position minus the hotspot.
- The pointed position is limited, not the picture.
- The last column is the width minus one.
- A test can compare the hotspot with the real picture.

## Next

[Lesson 0xA7 - Aseprite Pipeline Milestone](chapter-0xA7-aseprite-pipeline-milestone.md): all pictures together, checked by the program itself.
