# Lesson 0x30 - Text Renderer

> **Before you start:** [Lesson 0x2F - Input Devices](chapter-0x2F-input-devices.md)
>
> **Goal:** lay out text before drawing it. Wrap a paragraph to a measured width, respecting spaces, newlines and over-long words, then draw each line with alignment. The wrapping logic is pure and tested with a fake measurer; the demo draws with our own glyph atlas from `0x2E`.
>
> **Files:** [`lessons/0x30-text-renderer/`](../lessons/0x30-text-renderer/)

Controls: `Left`/`Right` change the wrap width, `A` cycles alignment, `Esc` exits.

By the end you will be able to explain the text pipeline, why measurement is abstracted behind a function pointer, how greedy word wrap works, the edge cases it must handle, and why laying out once and drawing many times is the right split.

## What you need

- Lesson `0x2F` finished
- `clang-format` for the format check

## The text pipeline

Drawing a paragraph is several stages:

```
string -> layout (wrap, align) -> glyph lookup -> quads -> pixels
              ^ this lesson
```

- **Layout** decides where lines break and how they align, given a width and a way to measure.
- **Glyph lookup** maps characters to atlas rectangles (`0x06`, `0x2E`).
- **Quads** are drawn per glyph (`0x07`).

Splitting layout out matters because it is pure logic: it takes text, a width and a measure function, and returns line ranges. No window, no GPU, fully testable. The same layout code will later serve dialogue boxes, tooltips, debug overlays and the UI from `0x27`.

## Measuring without a font

Layout needs to know how wide `"hello"` is, but the module should not depend on raylib's font. The answer is a callback:

```c
typedef int (*measure_fn)(const char *text, int len, void *user);
```

The caller supplies measurement: `atlas_measure` from `0x2E` in the game, a plain `len` in the tests. The `user` pointer carries any context - here, a pointer to our atlas. This is dependency injection in C - the same shape as `0x20`'s systems and `0x21`'s loaders.

## Greedy word wrap

```
for each line:
  take characters while they fit
  if the line was cut and a space exists, end at the last space
  skip spaces
  a newline always ends the line
```

The state: where the line starts, how far it can extend, and where the last space was.

The algorithm is greedy: each line takes as much as fits. It is not optimal (a different break can make the next line fit better), but it is linear, predictable and standard for plain text.

The core loop:

```c
int end = start;
while (text[end] && text[end] != '\n' &&
       (end == start ||
        measure(text + start, end + 1 - start, user) <= width))
  ++end;
```

The `end == start` clause guarantees at least one character per line - without it, a width smaller than a glyph would loop forever.

Then word preference:

```c
if (text[end] == '\0' || text[end] == '\n' || text[end] == ' ')
  return end;
```

`end` is the first character that did *not* go on the line. If it is the end of the text, a newline or a space, the line already stops exactly between two words, and there is nothing to repair. Otherwise the cut fell inside a word, and we back up to the last space.

Try `"aa bb cc"` with room for 5 characters:

```
index:  0 1 2 3 4 5 6 7
text:   a a _ b b _ c c
                  ^ end = 5, a space: keep "aa bb"
```

With room for 4, `end` is 4 and `text[4]` is `b`, the middle of a word. Backing up finds the space at index 2, so the line is `"aa"`. Forgetting the space check is an easy mistake to miss: the text still wraps and every word still appears, but the first example becomes `"aa"` and `"bb cc"`, one word short of what fits.

After a line, spaces are skipped so the next line does not start with them, and `\n` is consumed.

## The result

A layout is an array of line ranges:

```c
typedef struct {
  int start; // Byte offset of the first character.
  int len;   // Length in bytes.
} line_t;

typedef struct {
  line_t lines[LAYOUT_MAX];
  int count;
} layout_t;
```

Each line is a view into the original text - no copies, no allocation. The text must outlive the layout, the same borrowing rule as `0x1B`.

## Drawing

For each line:

1. Point at the first character, `text + start`. With the length beside it, no copy is needed.
2. Measure that range again for alignment.
3. Draw it with `atlas_text` at the aligned x and the line's y.

Alignment:

```
left:   x = margin
center: x = (screen_w - line_w) / 2
right:  x = screen_w - line_w - margin
```

The layout rectangle is drawn as a guide so you can see exactly what width the text was wrapped to.

## New words

| Word | Meaning |
| --- | --- |
| layout | deciding line breaks and alignment before drawing |
| measure callback | caller-supplied width function |
| greedy wrap | fill each line as much as fits |
| hard break | a newline that always ends a line |
| soft break | a break at a space |
| overlong word | a word wider than the line, broken by force |
| line range | start and length into the source text |
| alignment | left, center or right placement |
| justification | stretching spaces to fill a line |
| reflow | recomputing layout after a width change |

## The code

```
src/
  main.c      <- entry point
  game.c      <- paragraph, alignment and drawing
  game.h
  textlayout.c <- the wrapping algorithm
  textlayout.h
  atlas.c     <- glyph atlas, reused from 0x2E
  atlas.h
  packer.c    <- shelf packer, reused from 0x2E
  packer.h
tests/
  textlayout_test.c <- empty, short, words, newline, long word,
                       zero width, exact fit, cap, greedy, back up
```

`atlas.c/.h` and `packer.c/.h` are identical to Lesson `0x2E` and are not repeated here.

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
// src/textlayout.h
#ifndef TEXTLAYOUT_H
#define TEXTLAYOUT_H

// Maximum lines in one layout.
#define LAYOUT_MAX 64

/**
 * @brief Measures a byte range of text
 */
typedef int (*measure_fn)(const char *text, int len, void *user);

/**
 * @brief One wrapped line
 */
typedef struct {
  int start; // Byte offset of the first character.
  int len;   // Length in bytes.
} line_t;

/**
 * @brief Wrapped lines of a text
 */
typedef struct {
  line_t lines[LAYOUT_MAX]; // Lines in order.
  int count;                // Lines used.
} layout_t;

/**
 * @brief Greedy word wrap by measured width
 *
 * Breaks at spaces when possible, at a newline always, and inside a word
 * only when one word does not fit. At least one character goes on each line,
 * so a width of zero is safe.
 *
 * @param out layout
 * @param text text to wrap, not modified
 * @param width maximum line width in measure units
 * @param measure measuring function
 * @param user passed to measure
 * @return none
 */
void layout_wrap(layout_t *out, const char *text, int width, measure_fn measure,
                 void *user);

#endif // TEXTLAYOUT_H
```

```c
// src/textlayout.c
#include "textlayout.h"

/**
 * @brief Everything one wrap needs
 */
typedef struct {
  const char *text;   // Source text.
  int width;          // Maximum width.
  measure_fn measure; // Measuring function.
  void *user;         // Passed to measure.
} wrap_t;

/**
 * @brief End of the longest prefix that fits
 *
 * @param w wrap state
 * @param start line start
 * @return exclusive end offset
 */
static int line_end(wrap_t *w, int start) {
  int end = start;
  while (w->text[end] && w->text[end] != '\n' &&
         (end == start ||
          w->measure(w->text + start, end + 1 - start, w->user) <= w->width))
    ++end;
  return end;
}

/**
 * @brief Back up to the last space, if there is one
 *
 * @param text source
 * @param start line start
 * @param end current end
 * @return adjusted end
 */
static int word_end(const char *text, int start, int end) {
  if (text[end] == '\0' || text[end] == '\n' || text[end] == ' ')
    return end;
  for (int i = end - 1; i > start; --i)
    if (text[i] == ' ')
      return i;
  return end;
}

/**
 * @brief Wrap one line and return where the next starts
 *
 * @param out layout
 * @param w wrap state
 * @param start line start
 * @return next line start
 */
static int wrap_line(layout_t *out, wrap_t *w, int start) {
  int end = word_end(w->text, start, line_end(w, start));
  line_t *l = &out->lines[out->count++];
  l->start = start, l->len = end - start;
  while (w->text[end] == ' ')
    ++end;
  return w->text[end] == '\n' ? end + 1 : end;
}

void layout_wrap(layout_t *out, const char *text, int width, measure_fn measure,
                 void *user) {
  wrap_t w = {text, width, measure, user};
  out->count = 0;
  int start = 0;
  while (text[start] && out->count < LAYOUT_MAX)
    start = wrap_line(out, &w, start);
}
```

```c
// src/game.c
#include "game.h"
#include "atlas.h"
#include "textlayout.h"
#include "raylib.h"
#include "raymath.h"

// Screen pixels per atlas pixel.
#define SCALE 2.0f
// Line spacing in pixels.
#define LINE_H 24
// Width step per key press.
#define WIDTH_STEP 20
// Smallest and largest wrap width.
#define WIDTH_MIN 80
#define WIDTH_MAX (SCREEN_W - 40)

// Text being laid out.
static const char *TEXT =
    "The renderer takes a string and a width and decides where the lines "
    "break. Greedy wrapping fills each line with as many words as fit, then "
    "starts the next. A word longer than the line is broken in the middle, "
    "and a newline always ends a line. Measuring is a function pointer, so "
    "the same layout code works with any font.";
// Current wrap width in pixels.
static int wrap_width = 400;
// Current alignment.
static int align;
// Wrapped lines.
static layout_t lay;
// Our own glyph atlas from Lesson 0x2E.
static atlas_t font;

/**
 * @brief Measure a byte range with our glyph atlas
 *
 * @param text source
 * @param len bytes
 * @param user the atlas_t to measure with
 * @return width in pixels
 */
static int measure_text(const char *text, int len, void *user) {
  const atlas_t *a = user;
  return (int)(atlas_measure(a, text, len) * SCALE);
}

/**
 * @brief Recompute the wrapped lines
 *
 * @param none
 * @return none
 */
static void relayout(void) {
  layout_wrap(&lay, TEXT, wrap_width, measure_text, &font);
}

/**
 * @brief Left x for a line of a given width
 *
 * @param w line width
 * @return x in pixels
 */
static int align_x(int w) {
  if (align == 1)
    return (SCREEN_W - w) / 2;
  if (align == 2)
    return SCREEN_W - w - 20;
  return 20;
}

/**
 * @brief Draw one wrapped line
 *
 * @param i line index
 * @return none
 */
static void draw_line(int i) {
  const line_t *l = &lay.lines[i];
  const char *s = TEXT + l->start;
  float x = (float)align_x(measure_text(s, l->len, &font));
  Vector2 pen = {x, 90.0f + (float)(i * LINE_H)};
  atlas_text(&font, s, l->len, pen, SCALE, DARKGRAY);
}

/**
 * @brief Draw every wrapped line
 *
 * @param none
 * @return none
 */
static void draw_lines(void) {
  for (int i = 0; i < lay.count; ++i)
    draw_line(i);
}

/**
 * @brief Change the wrap width with the left and right keys
 *
 * @param none
 * @return none
 */
static void update_width(void) {
  int d = (int)(IsKeyPressed(KEY_RIGHT) - IsKeyPressed(KEY_LEFT)) * WIDTH_STEP;
  wrap_width = (int)Clamp((float)(wrap_width + d), WIDTH_MIN, WIDTH_MAX);
}

/**
 * @brief Read the keys and relayout
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_width();
  if (IsKeyPressed(KEY_A))
    align = (align + 1) % 3;
  relayout();
}

/**
 * @brief Draw the width, the guide box and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("width %d   lines %d", wrap_width, lay.count), 20, 20, 16,
           DARKGRAY);
  DrawRectangleLines(20, 80, wrap_width, lay.count * LINE_H + 8, LIGHTGRAY);
  DrawText("left/right: width   A: align   Esc: quit", 20, 400, 16, GRAY);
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
  draw_hud();
  draw_lines();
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
 * @brief Pack raylib's built-in font into our atlas
 *
 * @param none
 * @return true when every glyph fits
 */
static bool load_font(void) {
  Font source = GetFontDefault();
  if (!atlas_build(&font, source.glyphs, source.glyphCount))
    return false;
  atlas_upload(&font);
  return true;
}

/**
 * @brief Load the font and run until the window closes
 *
 * @param none
 * @return 0 on success, 1 when the font does not fit
 */
static int play(void) {
  bool ok = load_font();
  relayout();
  if (ok)
    loop();
  atlas_free(&font);
  return ok ? 0 : 1;
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x30: Text");
  SetTargetFPS(60);
  int code = play();
  CloseWindow();
  return code;
}
```

## Build and run

```sh
cd lessons/0x30-text-renderer
make run
```

Narrow the wrap width with `Left` and watch the paragraph reflow; press `A` to cycle alignment.

## Line by line

### `wrap_t`

Bundles the text, width, measure callback and its context so the helpers take one pointer instead of four arguments. Fewer parameters means shorter signatures and shorter functions.

### `line_end`

Grow the end while the next character exists, is not a newline, and the prefix still fits. The `end == start` short circuit takes the first character unconditionally - the progress guarantee.

Measuring the *whole prefix* each time is the simple version; see the performance note below.

### `word_end`

If the line stopped at the end of the text, at a newline or at a space, it already ends between words. Otherwise scan back for a space. A word longer than the whole line has no space to find, so the function returns the original `end` and the word is broken there.

### `wrap_line`

Compute the end, adjust to a word boundary, store the range, skip spaces, consume a newline. Returns the next start. Every path advances `start`, so the outer loop terminates.

### `layout_wrap`

Initialize the state, reset the count, and loop while text remains and lines remain. The `LAYOUT_MAX` cap prevents overflow of the fixed array - the capacity discipline again.

### `measure_text` in the game

`user` arrives as a `void *`, a pointer with no type. We know what we passed in, so we turn it back into an `atlas_t *`. `atlas_measure` answers in atlas pixels; multiplying by the scale of 2 gives screen pixels.

### `load_font` and `play`

`load_font` packs raylib's built-in glyph pictures into our atlas and sends the result to the GPU. `play` runs the loop only when that worked, and frees the atlas on the way out either way.

### `align_x`

Three cases by the alignment index. Center uses the measured line width, right uses the window and a margin.

### `draw_line`

Find the line's first character, measure for alignment, draw with `atlas_text`. Every line is a view of the source - nothing is copied into a new string.

### `update_width` and `update`

`Clamp` bounds the width, and `A` cycles alignment. Every frame relayouts - cheap here, and always correct after a resize. A real UI caches the layout and recomputes only when the text or width changes.

## Under the hood

- **The measure cost.** `line_end` measures a growing prefix for every character: for a line of n characters, n measurements each O(n) long - O(n^2) per line with a real font. A production wrapper measures word by word, or uses per-glyph advances from the atlas (`0x2E`'s `glyph_t.advance`) to accumulate in O(n).
- **Unicode line breaking.** Real text breaks at more than spaces: after hyphens, between CJK characters, around punctuation, per Unicode's UAX #14 rules. Our ASCII space rule is the simple case.
- **Hyphenation and justification.** Newspapers hyphenate to justify; games usually left-align or skip it.
- **Shaping.** Complex scripts need reordering and combining marks, done by HarfBuzz before layout. Our byte ranges assume one byte per character.
- **UTF-8.** A byte range can split a multibyte character if the width limit lands inside one. Real layouters measure by codepoint or grapheme, never mid-sequence.
- **Caching.** Layout is a pure function of (text, width, measure). Cache it and recompute on change - exactly what a UI wants.
- **Rich text.** Different styles, links or inline images need spans with per-range fonts and colors, a bigger data structure than one layout array.
- **Text as UI.** Menus, dialogue, tooltips and debug overlays all reuse this; the layout split is what makes that reuse possible.
- **Testing fonts headlessly.** Abstracting measurement lets the layout tests run with no window and no font - a fake measure is exact and fast.

## Testing

`make test` runs `tests/textlayout_test.c` against the real `textlayout.c` with a fake measurer (one unit per byte):

- empty text gives no lines
- text that fits is one line
- `"aa bb cc"` at width 5 becomes `"aa bb"` and `"cc"`
- `"one two three four"` at width 7 keeps `"one two"` together on the first line
- a cut inside a word backs up: at width 4, `"aa bb cc"` is three lines
- a newline forces a break
- an overlong word is broken
- width zero still progresses (one character per line)
- an exact fit stays on one line
- the line count stops at `LAYOUT_MAX`

The word-wrap and exact-fit tests pin the `word_end` guard; the zero-width test pins the progress guarantee.

## Common mistakes

- **Not guaranteeing progress.** Width smaller than one glyph loops forever.
- **Backing up when the cut already fell on a space.** The line loses a word that fits.
- **Forgetting to consume the newline.** An empty line appears.
- **Keeping the leading spaces of the next line.**
- **Copying the text into every line.** Byte ranges into the source are smaller and simpler - as long as the source outlives the layout.
- **Measuring with the wrong font or size.** Alignment drifts from drawing.
- **Not clamping the width.** Negative widths and overflow.
- **Splitting UTF-8 mid-character.** Byte ranges need codepoint awareness.
- **Relayouting every frame with an expensive measure.** Quadratic cost, obvious in a profile.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `Left` and `Right` change the width, and the lines break again at once, always between words.
- `A` moves the text to the left, the middle and the right of the same box.
- The text is drawn from the atlas that this program packed itself.
- `make test` passes, including the check that a space exactly at the end of a line is not lost or doubled.

## Exercises

1. Implement the same wrap using per-character advances instead of prefix measuring.
2. Add justification: distribute extra space among the spaces of a line.
3. Add hyphenation at a dictionary of allowed break points.
4. Cache the layout and recompute only when the width or text changes.
5. Make the measure UTF-8 aware so no character is split.
6. Add per-line colors and styles (rich text spans).
7. Draw the text twice, once in black shifted by 2 pixels, to give it a shadow.
8. Add scrolling for text taller than the window.

## Answers

1. Walk through the text once and add each character's advance to a running width. When it passes the limit, go back to the last space. Each character is measured once instead of once per prefix, so a line of 80 characters needs 80 steps, not about 3,240.
2. Take the free width and divide it by the number of spaces in the line. A line of 180 in a box of 200 with 4 spaces gets 5 extra pixels per space. Leave the last line of a paragraph alone.
3. Give each long word a list of places where it may break. When a word does not fit, use the last place whose first part plus a `-` fits. Add the hyphen when drawing; the text itself does not change.
4. Keep the last text, width and result. Compute again only when one of them differs. The text may change inside the same buffer, so compare a hash or a change counter and not the pointer.
5. Step by whole characters: bytes of the form `10xxxxxx` belong to the character before them. Never end a line in front of such a byte. The atlas also needs pictures for the new characters.
6. Store spans: start, length and color. While drawing, look up which span the current character is in. A bold style needs its own atlas and its own advances, so measuring must know the spans as well.
7. Draw the whole text in black at (x + 2, y + 2) first and then in color at (x, y). Drawing letter by letter would put the shadow of one letter on top of the one before.
8. Keep an offset in pixels, change it with the wheel and clamp it between 0 and `text height - box height`. Skip lines outside the box, and use `BeginScissorMode` for the ones that are half visible.

## What you learned

- Text is drawn through a pipeline: layout, glyph lookup, quads.
- Layout is pure logic when measurement is injected as a callback.
- Greedy word wrap fills lines, prefers spaces, honors newlines, breaks overlong words and always progresses.
- A layout is a list of byte ranges borrowed from the source text.
- Alignment needs the measured line width.
- Real text systems add Unicode rules, shaping, caching and codepoint awareness.

## Next

[Lesson 0x31 - Entity Component System](chapter-0x31-entity-component-system.md): entities as ids and components as data, the structure the whole game will use.
