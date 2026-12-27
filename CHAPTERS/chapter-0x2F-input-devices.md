# Lesson 0x2F - Input Devices

> **Before you start:** [Lesson 0x2E - Font Packing](chapter-0x2E-font-packing.md)
>
> **Goal:** turn keyboard, mouse and gamepad into one logical input state, with the tricky parts - deadzones, rescaling and button edges - in a tested module.
>
> **Files:** [`lessons/0x2F-input-devices/`](../lessons/0x2F-input-devices/)

Controls: `WASD` or the gamepad stick drive the stick widget, `Up`/`Down` change the deadzone, the mouse is drawn where it is, `Esc` exits.

By the end you will be able to explain how devices are polled, why a stick needs a deadzone, the difference between radial and axial deadzones, how to detect press and release edges, and why input mapping sits on top of devices.

## What you need

- Lesson `0x2E` finished
- `clang-format` for the format check

## Three devices, three shapes

| Device | Position | Buttons | Analog |
| --- | --- | --- | --- |
| Keyboard | none | keys, on/off | none |
| Mouse | screen (x, y) | buttons | wheel, delta |
| Gamepad | none | buttons | sticks, triggers |

Each has a different shape of data, but gameplay wants the same questions: *is move-right held?*, *was jump pressed this frame?*, *how far is the stick pushed?* A device layer normalizes them.

raylib exposes all three:

```c
IsKeyDown(KEY_D), IsKeyPressed(KEY_SPACE)
GetMousePosition(), GetMouseWheelMove(), IsMouseButtonPressed(MOUSE_BUTTON_LEFT)
IsGamepadAvailable(0), GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_X)
IsGamepadButtonDown(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN)
```

## Polling

There are no callbacks here. raylib collects OS events every frame (`PollInputEvents` inside `EndDrawing`, from `0x00`) and stores the current state. Your code asks questions during the next frame.

That is **polling**, and it has consequences:

- The state you read is from the previous frame's events.
- A press *and* release that both happen between two polls are missed, by `IsKeyDown` and by `IsKeyPressed`. raylib remembers one up-or-down state per key for this frame and one for the last frame, and `IsKeyPressed` compares them. If the key was up at both polls, nothing changed as far as the program can tell. At 60 FPS that takes a tap shorter than 16.7 ms, so it is rare, but it happens when a frame runs long. `GetKeyPressed` reads a small queue of presses instead, and does not miss them.
- Nothing is delivered while you are not asking - no queue to overflow.

Polling is simple and predictable. Event-driven input (a queue of device events) is the alternative, and `0x2B`'s event queue is how you would build it.

## Levels and edges

`IsKeyDown` is a **level**: true for every frame the key is held. `IsKeyPressed` is an **edge**: true only on the frame it goes down.

Our own `button_t` generalizes edges across any source:

```c
typedef struct {
  bool down; // Current state.
  bool prev; // State before the last update.
} button_t;

bool button_pressed(button_t *b, bool down) {
  bool pressed = down && !b->down;
  b->prev = b->down;
  b->down = down;
  return pressed;
}
```

Each call compares the new state with the *last* state, then shifts it back. The test caught an earlier version that compared against `prev` instead of `down`, so a held button reported "pressed" twice. Edge detection is exactly the kind of two-line logic that tests exist for.

`button_released` reads the last transition: `prev && !down`.

## Sticks drift, so deadzones

A physical stick never rests at exactly `(0, 0)`. Springs, wear and sensor noise leave it at something like `(0.03, -0.05)`. Without a deadzone, an idle character creeps.

A **deadzone** treats a central circle as zero:

```
if length <= dead: return (0, 0)
```

A naive version returns the stick value unchanged once it is outside the deadzone. That creates a jump: with a deadzone of 0.25 the output leaps from 0 straight to 0.25 as you cross the edge. The better version **rescales** the remaining range to `0..1`:

```
scale = min((length - dead) / (1 - dead), 1) / length
out = (x * scale, y * scale)
```

At `length = dead` the output is 0; at `length = 1` it is 1; between, it rises smoothly. The direction is preserved because both components are scaled by the same amount.

The `min(..., 1)` handles a length above 1. Hold `W` and `D` together and the input is `(1, 1)`, whose length is `sqrt(1 + 1) = 1.41`. Without the limit the output would be `(1.10, 1.10)`, length 1.55, and walking diagonally would be 55% faster than walking straight. With it the output is `(0.71, 0.71)`, length 1. Cheap gamepads also report corners a little past 1, and the same line fixes them.

Two styles:

- **Radial:** a circle around the center. Correct for sticks, and what we use.
- **Axial:** independent per-axis thresholds. Simpler, but a stick pushed diagonally feels different from one pushed straight.

The deadzone is clamped to `0..0.99` so the scale never divides by zero. Different sticks want different values - 0.2 to 0.3 is typical - which is why the demo lets you adjust it.

## Axis from keys

Keyboard input is digital, a stick is analog. `axis_from(pos, neg)` returns `1`, `0` or `-1` from two booleans, which is the same shape a stick axis has. Games can then treat "D held" and "stick right" identically:

```c
float x = axis_from(IsKeyDown(KEY_D), IsKeyDown(KEY_A));
```

## Devices, mapping, actions

Three layers:

```
device layer      raw keys, axes, buttons        (this lesson)
mapping layer     keys -> named actions          (0x0A)
game layer        ACTION_JUMP means jump
```

The device layer normalizes hardware; the mapping layer lets players rebind; the game speaks actions. Prompt glyphs ("press A" vs "press Space") come from knowing which device was last used.

## The demo

- The stick widget reads the gamepad's left stick when one is present, otherwise WASD, applies the deadzone and draws the knob.
- Four circles show the gamepad face buttons.
- The mouse crosshair follows the cursor and the wheel value is shown.
- The HUD lists the corrected stick, the deadzone and whether a gamepad is connected.

Move the stick around the deadzone edge and watch the knob stay centered until you pass it, then climb smoothly.

## New words

| Word | Meaning |
| --- | --- |
| device layer | normalization of hardware input |
| polling | reading current state each frame |
| level | true while held |
| edge | true only on the transition |
| deadzone | central area treated as zero |
| radial deadzone | circular threshold |
| axial deadzone | per-axis threshold |
| rescaling | mapping the remaining range back to 0..1 |
| drift | nonzero rest position of a stick |
| hot-plug | connecting or removing a device while running |
| mapping | assigning device inputs to actions |

## The code

```
src/
  main.c      <- entry point
  game.c      <- widgets and device display
  game.h
  inputdev.c  <- deadzone, axis, any-down and button edges
  inputdev.h
tests/
  inputdev_test.c <- inside, full, rescale, direction, clamp, axis,
                     any, edges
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
// src/inputdev.h
#ifndef INPUTDEV_H
#define INPUTDEV_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief Last state of one logical button
 */
typedef struct {
  bool down; // Current state.
  bool prev; // State before the last update.
} button_t;

/**
 * @brief Apply a radial deadzone and rescale the stick
 *
 * @param x horizontal axis, -1..1
 * @param y vertical axis, -1..1
 * @param dead deadzone radius, clamped to 0..0.99
 * @return corrected stick vector
 */
Vector2 stick_deadzone(float x, float y, float dead);

/**
 * @brief One axis from two booleans
 *
 * @param pos positive key held
 * @param neg negative key held
 * @return 1, 0 or -1
 */
float axis_from(bool pos, bool neg);

/**
 * @brief Whether any button in an array is down
 *
 * @param buttons button states
 * @param count number of buttons
 * @return true when one is down
 */
bool any_down(const bool *buttons, int count);

/**
 * @brief Update a button and report the press edge
 *
 * @param b button
 * @param down current state
 * @return true on the frame it goes down
 */
bool button_pressed(button_t *b, bool down);

/**
 * @brief Whether a button was released on the last update
 *
 * @param b button
 * @return true on the frame it goes up
 */
bool button_released(const button_t *b);

#endif // INPUTDEV_H
```

```c
// src/inputdev.c
#include "inputdev.h"
#include <math.h>

Vector2 stick_deadzone(float x, float y, float dead) {
  float len = sqrtf(x * x + y * y);
  dead = dead < 0.0f ? 0.0f : (dead > 0.99f ? 0.99f : dead);
  if (len <= dead || len == 0.0f)
    return (Vector2){0, 0};
  float scale = fminf((len - dead) / (1.0f - dead), 1.0f) / len;
  return (Vector2){x * scale, y * scale};
}

float axis_from(bool pos, bool neg) { return (float)pos - (float)neg; }

bool any_down(const bool *buttons, int count) {
  for (int i = 0; i < count; ++i)
    if (buttons[i])
      return true;
  return false;
}

bool button_pressed(button_t *b, bool down) {
  bool pressed = down && !b->down;
  b->prev = b->down;
  b->down = down;
  return pressed;
}

bool button_released(const button_t *b) { return b->prev && !b->down; }
```

```c
// src/game.c
#include "game.h"
#include "inputdev.h"
#include "raylib.h"
#include <math.h>

// Stick radius on screen.
#define STICK_R 80.0f
// Center of the stick widget.
#define STICK_X 200.0f
#define STICK_Y 200.0f
// Deadzone step per key press.
#define DEAD_STEP 0.05f

// Stick deadzone, adjustable.
static float dead = 0.25f;

/**
 * @brief Read the left stick from a gamepad, or WASD
 *
 * @param none
 * @return raw stick vector
 */
static Vector2 raw_stick(void) {
  if (IsGamepadAvailable(0))
    return (Vector2){GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_X),
                     GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_Y)};
  return (Vector2){axis_from(IsKeyDown(KEY_D), IsKeyDown(KEY_A)),
                   axis_from(IsKeyDown(KEY_S), IsKeyDown(KEY_W))};
}

/**
 * @brief Draw the stick base and knob
 *
 * @param s corrected stick
 * @return none
 */
static void draw_stick(Vector2 s) {
  DrawCircleLines((int)STICK_X, (int)STICK_Y, STICK_R, GRAY);
  DrawCircle((int)(STICK_X + s.x * STICK_R), (int)(STICK_Y + s.y * STICK_R),
             12.0f, MAROON);
}

/**
 * @brief Draw four gamepad face buttons
 *
 * @param none
 * @return none
 */
static void draw_buttons(void) {
  bool pads[4] = {IsGamepadButtonDown(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN),
                  IsGamepadButtonDown(0, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT),
                  IsGamepadButtonDown(0, GAMEPAD_BUTTON_RIGHT_FACE_LEFT),
                  IsGamepadButtonDown(0, GAMEPAD_BUTTON_RIGHT_FACE_UP)};
  for (int i = 0; i < 4; ++i)
    DrawCircle(380 + i * 40, 200, 14.0f, pads[i] ? MAROON : LIGHTGRAY);
}

/**
 * @brief Draw the mouse position and wheel
 *
 * @param none
 * @return none
 */
static void draw_mouse(void) {
  Vector2 m = GetMousePosition();
  DrawCircleLines((int)m.x, (int)m.y, 10.0f, BLUE);
  DrawText(TextFormat("wheel %.1f", GetMouseWheelMove()), 560, 240, 16, GRAY);
}

/**
 * @brief Draw the stick, buttons and mouse widgets
 *
 * @param s corrected stick
 * @return none
 */
static void draw_widgets(Vector2 s) {
  draw_stick(s);
  draw_buttons();
  draw_mouse();
}

/**
 * @brief Draw the values and the hints
 *
 * @param s corrected stick
 * @return none
 */
static void draw_hud(Vector2 s) {
  DrawText(TextFormat("stick %.2f %.2f  deadzone %.2f", s.x, s.y, dead), 20, 20,
           16, DARKGRAY);
  DrawText(TextFormat("gamepad: %s",
                      IsGamepadAvailable(0) ? GetGamepadName(0) : "none"),
           20, 40, 16, GRAY);
  DrawText("WASD stick  up/down deadzone  Esc quit", 20, 320, 16, GRAY);
}

/**
 * @brief Read the deadzone keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_UP))
    dead = fminf(dead + DEAD_STEP, 0.9f);
  if (IsKeyPressed(KEY_DOWN))
    dead = fmaxf(dead - DEAD_STEP, 0.0f);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  Vector2 s = stick_deadzone(raw_stick().x, raw_stick().y, dead);
  BeginDrawing();
  ClearBackground(RAYWHITE);
  draw_widgets(s);
  draw_hud(s);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x2F: Input Devices");
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x2F-input-devices
make run
```

Press `Up`/`Down` to change the deadzone and watch the knob's response change.

## Line by line

### `stick_deadzone`

Compute the length, clamp the deadzone, return zero inside it, otherwise scale the vector so its new length is `(len - dead) / (1 - dead)`, but never more than 1. Dividing by `len` converts to a unit direction first. The `len == 0` guard avoids a division by zero even when `dead` is 0.

### `axis_from`

`(float)pos - (float)neg`: both gives 0, one gives +-1. The same shape as the keyboard axis in earlier lessons.

### `any_down`

Short-circuit scan over a bool array. Used for "any button pressed" checks.

### `button_pressed`

Compare with the previous `down`, then shift `prev` and `down`. The comparison must use `b->down` (the last state), not `b->prev` (the one before it) - the bug the test caught.

### `button_released`

A release is a falling edge: the previous frame was down and this one is up.

### `raw_stick`

Gamepad first (if one is connected), keyboard otherwise. Both produce a `Vector2` in `-1..1`, so the rest of the code does not care which device it was.

### `draw_stick`

A circle for the range and a knob at `center + stick * radius`. The knob position is the visual proof of the deadzone and rescaling.

### The rest

Face-button circles lit by `IsGamepadButtonDown`, the mouse crosshair and wheel, and the HUD values. The deadzone keys adjust the value used next frame.

## Under the hood

- **Device APIs.** raylib wraps GLFW on desktop. Gamepads arrive through the OS (IOKit/GameController on macOS, XInput on Windows, evdev on Linux), and their axis ranges and button layouts differ.
- **Layout conventions.** Xbox, PlayStation and Switch pads disagree about button names and positions - "A" is physically different. A device layer maps them to logical names and draws the right glyph.
- **Axis conventions.** Some pads report Y up-positive, others down-positive; triggers may be `-1..1` or `0..1`. Normalize at the boundary.
- **Response curves.** After the deadzone, many games apply a curve (`out = pow(scaled, 1.5)`) for finer control near the center. The deadzone is only the first step.
- **Mouse.** Position is absolute; games often use raw delta with relative mode and hide the cursor for look controls. Acceleration and sensitivity are separate layers.
- **Polling rate and latency.** Devices update 125-1000 times per second; the game samples once per frame. Input latency is at least one frame plus device and display latency.
- **Fixed timestep.** With `0x0B`'s simulation, input should be sampled once per frame and consumed by the ticks, or buffered per tick. Reading inside a tick can duplicate or miss edges.
- **Replay.** Recording device state per frame is the basis of input replays and ghost runs.
- **Hot-plug.** Pads connect mid-game; check availability every frame instead of caching it at startup.
- **Accessibility.** Remappable controls, hold/toggle options, sensitivity sliders - input design is player-facing.

## Testing

`make test` runs `tests/inputdev_test.c` against the real `inputdev.c`:

- inside the deadzone, and exactly at it, the stick is zero
- full deflection stays full length
- slightly outside, the magnitude is rescaled from zero
- direction is preserved and full tilt is magnitude 1
- two keys at once, `(1, 1)`, give `(0.707, 0.707)` and not a longer vector
- an extreme deadzone is clamped instead of dividing by zero
- two booleans become one axis, including both held
- any-down scans the array
- press and release edges fire once

The rescale and edge tests are the ones that catch real bugs - the edge test already caught one.

## Common mistakes

- **No deadzone.** Idle drift moves the character.
- **Deadzone without rescaling.** A jump when crossing the threshold.
- **Axial deadzone on a stick.** Diagonal feel differs from straight.
- **A deadzone of 1.** Division by zero; clamp.
- **Comparing with `prev` instead of the last state.** Double edges.
- **Caching gamepad availability.** Hot-plug breaks it.
- **Reading input inside a fixed-step tick.** Edges duplicate.
- **Assuming `IsKeyPressed` works like `IsKeyDown`.** One is an edge.
- **Not normalizing diagonal keyboard movement.** It was `0x0C`'s lesson. Here the keys go through `stick_deadzone`, which limits the length to 1 for keys and sticks alike.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Hold `D` and `S`: the knob goes to the edge of the circle, not into the corner of the square around it.
- `Up` makes the deadzone larger, and a gamepad that lies still shows 0.00 on both axes.
- The program works the same without any gamepad connected.
- `make test` passes, including the check that an extreme deadzone does not divide by zero.

## Exercises

1. Add a response curve after the deadzone and a key to change it.
2. Draw the deadzone circle and the raw stick position alongside the corrected one.
3. Add trigger axes and show them as bars.
4. Support two gamepads and show both sticks.
5. Record this frame's device state and replay it.
6. Add mouse-look with a hidden cursor.
7. Map the stick and buttons to actions using `0x0A`'s table.
8. Show the correct button glyph for the last used device.

## Answers

1. Raise the length to a power and keep the direction: at power 2, half a push gives a quarter of the speed. Fine aiming gets easier, and a full push still gives 1.
2. Draw the raw stick as a gray dot and the corrected one as a red dot, and a circle with radius `deadzone * widget radius`. Inside the circle the red dot sits in the middle while the gray one moves.
3. raylib reports triggers from -1 (released) to 1 (pressed), so use `(value + 1) / 2`. The bar's width is that number times its full width. Give triggers a small deadzone too.
4. Loop over gamepads 0 and 1, check `IsGamepadAvailable(i)`, and keep one struct of buttons and sticks for each. Sharing the press state would make one player's press hide the other's.
5. Put everything you read in one frame into a struct, and store one struct per frame. For the replay take it from the array instead of the devices. This works because the game reads the struct and never the devices.
6. Call `DisableCursor()` once. Then add `GetMouseDelta().x * 0.003` to the yaw. Do not multiply by `dt`: the delta is already the movement of this whole frame.
7. Let each action have a key, a button and an axis, and ask "is `jump` down?" instead of "is `Space` down?". The rest of the game never learns which device was used.
8. Remember which device last gave any input. Show `E` for the keyboard and `A` for the gamepad. Switch on a press or a stick outside its deadzone; a stick that trembles would make the symbol flicker.

## What you learned

- Keyboard, mouse and gamepad have different shapes, normalized into one input state.
- Polling reads state each frame; edges detect transitions.
- A radial deadzone with rescaling removes drift without a jump, and must be clamped.
- `axis_from` turns digital keys into the same `-1..1` shape as a stick.
- Button press and release are edges computed against the last state.
- Device normalization, action mapping and game logic are separate layers.

## Next

[Lesson 0x30 - Text Renderer](chapter-0x30-text-renderer.md): wrapping a paragraph and drawing it with our own glyph atlas.
