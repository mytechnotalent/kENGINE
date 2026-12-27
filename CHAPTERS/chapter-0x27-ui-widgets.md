# Lesson 0x27 - UI Widgets

> **Before you start:** [Lesson 0x26 - 2D Renderer](chapter-0x26-2d-renderer.md)
>
> **Goal:** build a button and a slider with immediate-mode UI - widgets as plain functions called every frame, with hot/active tracking, and the interaction logic kept pure enough to test with fake mouse input.
>
> **Files:** [`lessons/0x27-ui-widgets/`](../lessons/0x27-ui-widgets/)

Controls: click the button, drag the slider, `Esc` exits.

By the end you will be able to explain immediate mode versus retained mode, what hot and active mean, why a button activates on press but clicks on release, why widgets need stable ids, and why a frame has a begin and an end.

## What you need

- Lesson `0x26` finished
- `clang-format` for the format check

## Two ways to build a UI

**Retained mode** keeps a tree of widget objects alive between frames:

```c
button_t *b = button_create(parent, "Play");
button_set_position(b, 40, 80);
```

The tree persists; you modify it and the framework redraws it. This is how native toolkits and most UI frameworks work. Layout, animation and accessibility come built in, and the cost is the synchronization between your game state and the widget tree.

**Immediate mode** (IMGUI) keeps no tree at all. Every frame you *call* the widgets:

```c
if (ui_button(&ui, 1, rect))
  ++count;
ui_slider(&ui, 2, slider, &value);
```

The widget draws itself and returns what happened. The only persistent state is a small context (hot, active, keyboard focus) - everything else lives in your variables. Dear ImGui popularized this for tools, and it is excellent for debug panels and simple game menus.

Trade-offs:

| Immediate mode | Retained mode |
| --- | --- |
| no tree to sync | layout and theming built in |
| layout is your code | widgets persist and animate |
| trivially data-driven | harder to inspect at run time |
| state must live outside | state lives in the widgets |

For a small game's HUD and menus, immediate mode is a good fit.

## Hot and active

Two ids, borrowed from the classic IMGUI terminology:

- **hot:** the widget under the mouse *right now*.
- **active:** the widget being pressed or dragged, until the button is released.

```
mouse down inside button A:  hot = A, active = A
mouse still down:            hot = A, active = A
mouse dragged off:           hot = 0, active = A   (still captured)
mouse up outside:            active cleared, no click
mouse up inside:             click!
```

`active` is what makes dragging work: once you press, the widget keeps receiving input even if the mouse leaves its rectangle - the slider depends on it. Only one widget is active at a time, which is why it is a single id.

## The frame

```c
ui_begin(&ui, mouse, down, pressed);   // input for this frame, hot = 0
if (ui_button(&ui, 1, btn)) ...
ui_slider(&ui, 2, sld, &value);
ui_end(&ui);                          // release clears active
```

Why an end? Because the button needs `active` during the *release* frame to decide the click, and it must be cleared afterwards. Clearing at the start of the next frame is too late for the same frame's widgets... actually clearing at the start of the release frame is too *early*: the button would see `active == 0` and never click. Clearing at the end is exactly right.

This is a real bug the tests caught while the lesson was built: `ui_begin` cleared `active` on release, so buttons never fired. Moving the clear to `ui_end` fixed it.

## Button semantics

```c
bool over = ui_track(ui, id, rect);   // sets hot, captures active on press
return over && ui->active == id && !ui->down;
```

- Press inside: `active = id`.
- Release inside: `over`, `active == id`, not down -> click.
- Release outside: `over` is false -> no click, and `ui_end` clears active.

This is the standard button: it can be cancelled by dragging off before releasing.

## Slider semantics

```c
ui_track(ui, id, rect);
bool drag = ui->active == id && ui->down;
if (drag)
  slider_set(ui, rect, value);
return drag;
```

Once pressed, `active` keeps it dragging outside the rectangle, and the value is the mouse x mapped to `0..1` and clamped. The rectangle must have a positive width or the division is meaningless.

## The code

```
src/
  main.c      <- entry point
  game.c      <- widgets and drawing
  game.h
  ui.c        <- hot/active, button and slider
  ui.h
tests/
  ui_test.c   <- begin, click, release outside, hot, drag, clamp, idle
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
// src/ui.h
#ifndef UI_H
#define UI_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief Immediate-mode UI state for one frame
 */
typedef struct {
  Vector2 mouse; // Mouse position in screen pixels.
  bool down;     // Left button held.
  bool pressed;  // Left button went down this frame.
  int hot;       // Widget under the mouse, 0 for none.
  int active;    // Widget being pressed, 0 for none.
} ui_t;

/**
 * @brief Start a frame with the current input
 *
 * @param ui state
 * @param mouse mouse position
 * @param down left button held
 * @param pressed left button went down this frame
 * @return none
 */
void ui_begin(ui_t *ui, Vector2 mouse, bool down, bool pressed);

/**
 * @brief Standard button
 *
 * Becomes active when pressed inside and reports a click when released
 * inside.
 *
 * @param ui state
 * @param id widget id, nonzero
 * @param rect widget rectangle
 * @return true when clicked this frame
 */
bool ui_button(ui_t *ui, int id, Rectangle rect);

/**
 * @brief Horizontal drag slider
 *
 * @param ui state
 * @param id widget id, nonzero
 * @param rect widget rectangle with positive width
 * @param value in/out value in 0..1
 * @return true while being dragged
 */
bool ui_slider(ui_t *ui, int id, Rectangle rect, float *value);

/**
 * @brief Finish a frame, clearing the pressed widget
 *
 * @param ui state
 * @return none
 */
void ui_end(ui_t *ui);

#endif // UI_H
```

```c
// src/ui.c
#include "ui.h"
#include "raylib.h"

void ui_begin(ui_t *ui, Vector2 mouse, bool down, bool pressed) {
  ui->mouse = mouse, ui->down = down, ui->pressed = pressed;
  ui->hot = 0;
}

/**
 * @brief Update hot and active for one widget
 *
 * @param ui state
 * @param id widget id
 * @param rect widget rectangle
 * @return true when the mouse is inside
 */
static bool ui_track(ui_t *ui, int id, Rectangle rect) {
  bool over = CheckCollisionPointRec(ui->mouse, rect);
  if (over)
    ui->hot = id;
  if (over && ui->pressed)
    ui->active = id;
  return over;
}

/**
 * @brief Clamp a value to 0..1
 *
 * @param v value
 * @return clamped value
 */
static float ui_clamp01(float v) {
  return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

bool ui_button(ui_t *ui, int id, Rectangle rect) {
  bool over = ui_track(ui, id, rect);
  return over && ui->active == id && !ui->down;
}

/**
 * @brief Store the dragged slider position
 *
 * @param ui state
 * @param rect slider rectangle
 * @param value receives the value
 * @return none
 */
static void slider_set(ui_t *ui, Rectangle rect, float *value) {
  *value = ui_clamp01((ui->mouse.x - rect.x) / rect.width);
}

bool ui_slider(ui_t *ui, int id, Rectangle rect, float *value) {
  ui_track(ui, id, rect);
  bool drag = ui->active == id && ui->down;
  if (drag)
    slider_set(ui, rect, value);
  return drag;
}

void ui_end(ui_t *ui) {
  if (!ui->down)
    ui->active = 0;
}
```

```c
// src/game.c
#include "game.h"
#include "ui.h"
#include "raylib.h"

// Button rectangle.
static const Rectangle BTN = {40, 80, 160, 40};
// Slider rectangle.
static const Rectangle SLD = {40, 160, 240, 24};

// UI state for this frame.
static ui_t ui;
// Clicks on the button.
static int count;
// Slider value, 0..1.
static float value = 0.5f;

/**
 * @brief Run the widgets for this frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  ui_begin(&ui, GetMousePosition(), IsMouseButtonDown(MOUSE_BUTTON_LEFT),
           IsMouseButtonPressed(MOUSE_BUTTON_LEFT));
  if (ui_button(&ui, 1, BTN))
    ++count;
  ui_slider(&ui, 2, SLD, &value);
  ui_end(&ui);
}

/**
 * @brief Draw the button and its click count
 *
 * @param none
 * @return none
 */
static void draw_button(void) {
  Color c = ui.hot == 1 ? LIGHTGRAY : GRAY;
  DrawRectangleRec(BTN, c);
  DrawRectangleLinesEx(BTN, 2.0f, DARKGRAY);
  DrawText(TextFormat("clicked %d", count), (int)BTN.x + 12, (int)BTN.y + 10,
           20, DARKGRAY);
}

/**
 * @brief Draw the slider and its knob
 *
 * @param none
 * @return none
 */
static void draw_slider(void) {
  DrawRectangleRec(SLD, LIGHTGRAY);
  float knob = SLD.x + value * SLD.width;
  DrawRectangle((int)knob - 4, (int)SLD.y - 4, 8, (int)SLD.height + 8, MAROON);
  DrawRectangleLinesEx(SLD, 1.0f, DARKGRAY);
}

/**
 * @brief Draw the value and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("value %.2f", value), 40, 200, 16, DARKGRAY);
  DrawText("click the button, drag the slider", 40, 30, 16, GRAY);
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
  draw_button();
  draw_slider();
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

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x27: Widgets");
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x27-ui-widgets
make run
```

Click the button and watch the counter; drag the slider and watch the knob and value.

## Line by line

### `ui_t`

The persistent-ish context: this frame's input plus the two ids. It must survive between frames for `active` to work, which is why the game keeps it in a static and the tests zero-initialize it.

### `ui_begin`

Stores the input and clears `hot` - hover is recomputed every frame. It deliberately does not touch `active`: the pressed widget must survive until release.

### `ui_track`

The shared core of every widget:

```c
bool over = CheckCollisionPointRec(ui->mouse, rect);
if (over)
  ui->hot = id;
if (over && ui->pressed)
  ui->active = id;
return over;
```

Hit test, set hover, capture on press. Note that `hot` is overwritten by later widgets in the same frame if they overlap - the last widget drawn on top wins, matching what the user sees.

### `ui_button`

Tracks, then reports a click only when the mouse is released over the widget that was pressed. Pressing and dragging away cancels.

### `slider_set` and `ui_slider`

The slider maps the mouse x across the rectangle to `0..1` and clamps. Dragging continues outside the rectangle because `active` is checked, not `over`. The push happens only while `down`.

### `ui_end`

Clears `active` on release, after every widget has had a chance to see it. The frame order is what makes release-click work.

### `update` in the game

Passes real mouse input, calls both widgets, then ends the frame. Seven lines - the UI is data and function calls, not a tree.

### `draw_button` and `draw_slider`

Widgets are *drawn by the game* using the state the widget functions updated: the button color reads `ui.hot`, the knob position reads `value`. The logic and the painting are separate - which is why the logic is testable without a window.

## Under the hood

- **Ids.** Here they are small integers. A real IMGUI hashes the widget's name and location into an id, or takes an explicit one, so identity is stable across frames even as the layout changes.
- **Keyboard focus.** A full UI adds `focus` for Tab navigation, Enter activation and text input. The same hot/active pattern extends to it.
- **Ordering and overlays.** Widgets are evaluated in call order; a popup drawn later covers earlier ones, and `hot` ends up on the topmost. Modal dialogs need an explicit "block input below" rule.
- **Layout.** Immediate mode has no automatic layout; you compute rectangles with a cursor, rows, or a layout helper. That is code - flexible and verbose.
- **Text input.** Typing needs a focused widget, a cursor, selection and the character queue from `0x06`.
- **DPI and scaling.** Rectangles are in screen pixels; on a Retina display raylib reports scaled coordinates. A UI scale factor keeps widgets physically sized.
- **Event-driven vs immediate.** A retained toolkit reacts to events; an IMGUI polls state each frame. Polling is simpler to reason about and redraws everything, which is fine for small UIs.
- **Accessibility.** Immediate mode makes screen-reader integration harder - a known weakness.
- **The frame lifecycle.** Begin -> widgets -> end is the invariant that keeps `active` correct, and the bug this lesson hit proves why the order matters.

## Testing

`make test` runs `tests/ui_test.c` against the real `ui.c`:

- begin stores the input and clears hot
- pressing inside then releasing inside clicks once, and end clears active
- releasing outside does not click
- only the hovered widget is hot
- dragging the slider sets the value
- the value clamps at the ends while dragging
- a slider does not move when the drag started elsewhere

The tests drive frames by calling `ui_begin`, the widget, and `ui_end` with chosen mouse states - no window needed. The release-outside test is the one that pins the button's cancel behavior.

## Common mistakes

- **Clearing active too early.** Release clicks never fire.
- **Clearing active too late.** The widget stays captured.
- **Using rectangle overlap instead of the active id for dragging.** The slider jumps when the mouse leaves.
- **Duplicated ids.** Two widgets share hover and press state.
- **Uninitialized `ui_t`.** `active` holds garbage on the first frame - zero it.
- **Zero-width slider rectangles.** Division by zero.
- **Forgetting to clamp slider values.**
- **Mixing drawing and logic.** Widgets become untestable.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Press the button, move the mouse away and release: the counter does not change.
- Press inside and release inside: it goes up by exactly one.
- Drag the slider and leave it at the right side: the value stays at 1.00.
- Press on empty space and move over the slider while holding: the value does not change.

## Exercises

1. Add a checkbox widget with a `bool *value`.
2. Add keyboard focus with Tab and Enter.
3. Add a text field using `GetCharPressed` and `edit` from `0x06`.
4. Draw widgets in a scrollable panel.
5. Add a `disabled` flag that ignores input.
6. Hash widget names into ids instead of passing integers.
7. Add a dropdown widget.
8. Theme the widgets from the palette in `0x23`.

## Answers

1. Use `ui_button` for the box; when it returns true, set `*value = !*value`. Draw a filled square when the value is true. The widget needs no state of its own, because the `bool` belongs to the caller.
2. Store a `focus` id. `Tab` moves it to the next widget, `Enter` acts like a click on the focused one. Draw a thicker outline around it, or the player cannot see where the focus is.
3. When the field is active or focused, feed `GetCharPressed` into it. Only one field may take characters, so the check on the id is essential. Lesson `0x2A` builds the full editor.
4. Subtract the scroll offset from each widget's y, and wrap the drawing in `BeginScissorMode`. Ignore the mouse outside the panel as well: a widget that is hidden by scrolling must not be clickable.
5. Return false at the start of the widget when the flag is set, before `ui_track` runs, so it becomes neither hot nor active. Draw it in a paler color.
6. Hash the text with the function from `0x11` and avoid 0, because 0 means "no widget". Two buttons called "OK" would share an id; add the panel's name to the text you hash.
7. Closed, it is one button. Open, it draws a list of buttons under it. Draw the open list last so it covers other widgets, and let it take the mouse first.
8. Keep a struct with palette indices for background, border and text. Drawing code asks the theme and never names a color. A dark theme is then a second struct.

## What you learned

- Immediate-mode UI keeps no widget tree: widgets are functions called every frame with external state.
- `hot` is the hovered widget; `active` is the pressed one, captured until release.
- A button activates on press and clicks on release inside, so it can be cancelled.
- A slider keeps dragging outside its rectangle because it follows `active`.
- The frame is begin -> widgets -> end, and clearing `active` in the right place matters.
- Separating widget logic from drawing makes the interaction testable with fake input.

## Next

[Lesson 0x28 - Debug Draw](chapter-0x28-debug-draw.md): lines, boxes, text
overlays and the tools that make the engine's internals visible.
