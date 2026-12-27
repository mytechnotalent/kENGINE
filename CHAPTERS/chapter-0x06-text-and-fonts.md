# Lesson 0x06 - Text and Fonts

> **Before you start:** [Lesson 0x05 - Debugging with lldb](chapter-0x05-debugging-with-lldb.md)
>
> **Goal:** learn what a string is in memory, how a font turns characters into pixels, and how to measure and draw text. You type into a bounded line, resize it, and watch the font's texture atlas.
>
> **Files:** [`lessons/0x06-text-and-fonts/`](../lessons/0x06-text-and-fonts/)

Controls: type to add text, `Backspace` deletes, `Up`/`Down` change the font
size, `Left`/`Right` change the letter spacing, `Delete` clears (on a Mac laptop, `Fn` + `Backspace`), `Esc`
exits.

By the end you will be able to explain what a C string is, why it needs a
terminator, what a glyph and an atlas are, the difference between drawing and
measuring text, and how a typed character becomes a pixel on screen.

## What you need

- Lesson `0x05` finished
- `clang-format` for the format check

## What text actually is

When you see `Hello` on screen, the computer sees a number for `H`, a number for
`e`, and so on. Each number is a **codepoint**: an index into the Unicode table
of every character in every writing system. `'A'` is 65, `'a'` is 97, `'0'` is
48.

```
'H' = 72    'e' = 101    'l' = 108    'l' = 108    'o' = 111
```

A **glyph** is the picture of a character. A font stores all its glyphs in one
big image called an **atlas**: a grid of little pictures, one per character. The
`Font` struct holds that texture and a table of rectangles saying where each
glyph lives.

```
atlas texture (128x128 for raylib's default font)
+----------------------------------+
| !"#$%&'()*+,-./0123456789:;<=>?@  |
| ABCDEFGHIJKLMNOPQRSTUVWXYZ[\]^_`  |
| abcdefghijklmnopqrstuvwxyz{|}~... |
+----------------------------------+
        ^ the glyph for 'A'
```

Drawing text means: for each character, look up its rectangle in the atlas and
draw that piece of the picture at the cursor. Each glyph becomes a small quad -
two triangles with a texture - exactly like the rectangles from `0x01`, with a
picture glued on.

## C strings

A C string is an array of `char` ending with a zero byte, written `'\0'`. The
zero marks the end; the rest of the array may contain anything.

```
"abc" in a buffer of 8:

index:   0    1    2    3    4    5    6    7
       +----+----+----+----+----+----+----+----+
       | a  | b  | c  | \0 | ?  | ?  | ?  | ?  |
       +----+----+----+----+----+----+----+----+
```

The **length** is 3, but the **buffer** must hold 4 bytes to include the
terminator. That off-by-one is the first bug every C programmer meets, so this
lesson's buffer is deliberately sized `EDIT_MAX + 1`.

`strlen` walks the array counting until it finds the zero. It does not know the
buffer's size, which is why a missing terminator turns into a read past the end.

`char` is one byte. On this platform it is signed, so it holds -128..127. The
bytes of a UTF-8 string can be above 127; storing them in `char` is fine, comparing them as characters is not. More on that below.

## New words

| Word | Meaning |
| --- | --- |
| character | one symbol, such as `A` or `#` |
| codepoint | the number identifying a character in Unicode |
| ASCII | the first 128 codepoints, one byte each |
| UTF-8 | a variable-length byte encoding of codepoints |
| string | a char array ending in a zero byte |
| terminator | the `'\0'` that marks the end |
| buffer | an array with a fixed capacity |
| capacity | the most bytes the buffer can hold |
| length | how many characters are stored now |
| glyph | the picture of a character |
| atlas | one image holding many glyphs |
| advance | how far the cursor moves after a glyph |
| kerning | adjusting the advance between specific pairs |
| measure | computing text width without drawing it |

## The code

```
src/
  main.c      <- entry point
  game.c      <- typing, measuring, atlas drawing
  game.h
  edit.c      <- the bounded line
  edit.h
tests/
  edit_test.c <- empty, full and overflow cases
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
// src/edit.h
#ifndef EDIT_H
#define EDIT_H

#include <stdbool.h>

// Maximum number of characters, not counting the terminator.
#define EDIT_MAX 64

/**
 * @brief Clear the line
 *
 * @param line buffer of EDIT_MAX + 1 bytes
 * @return none
 */
void edit_clear(char *line);

/**
 * @brief Append a character when there is room
 *
 * @param line buffer of EDIT_MAX + 1 bytes
 * @param c character
 * @return true when it was appended
 */
bool edit_append(char *line, char c);

/**
 * @brief Remove the last character
 *
 * @param line buffer of EDIT_MAX + 1 bytes
 * @return none
 */
void edit_backspace(char *line);

/**
 * @brief Current length
 *
 * @param line buffer of EDIT_MAX + 1 bytes
 * @return number of characters
 */
int edit_len(const char *line);

#endif // EDIT_H
```

```c
// src/edit.c
#include "edit.h"
#include <string.h>

void edit_clear(char *line) { line[0] = '\0'; }

int edit_len(const char *line) { return (int)strlen(line); }

bool edit_append(char *line, char c) {
  int len = edit_len(line);
  if (len >= EDIT_MAX)
    return false;
  line[len] = c;
  line[len + 1] = '\0';
  return true;
}

void edit_backspace(char *line) {
  int len = edit_len(line);
  if (len > 0)
    line[len - 1] = '\0';
}
```

```c
// src/game.c
#include "game.h"
#include "edit.h"
#include "raylib.h"

// Smallest and largest font size in pixels.
#define MIN_SIZE 10
#define MAX_SIZE 80
// Font size step per key press.
#define SIZE_STEP 5

// Text being edited.
static char line[EDIT_MAX + 1];
// Font size in pixels.
static int font_size = 40;
// Extra pixels between glyphs.
static int spacing = 2;

/**
 * @brief Apply the font size keys
 *
 * @param none
 * @return none
 */
static void style_step_size(void) {
  if (IsKeyPressed(KEY_UP) && font_size < MAX_SIZE)
    font_size += SIZE_STEP;
  if (IsKeyPressed(KEY_DOWN) && font_size > MIN_SIZE)
    font_size -= SIZE_STEP;
}

/**
 * @brief Apply the spacing keys
 *
 * @param none
 * @return none
 */
static void style_step_spacing(void) {
  if (IsKeyPressed(KEY_RIGHT))
    ++spacing;
  if (IsKeyPressed(KEY_LEFT) && spacing > 0)
    --spacing;
}

/**
 * @brief Append typed characters and handle backspace
 *
 * @param none
 * @return none
 */
static void update_text(void) {
  int c;
  while ((c = GetCharPressed()) > 0)
    edit_append(line, (char)c);
  if (IsKeyPressed(KEY_BACKSPACE))
    edit_backspace(line);
}

/**
 * @brief Read typing, clear and style keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_text();
  if (IsKeyPressed(KEY_DELETE))
    edit_clear(line);
  style_step_size();
  style_step_spacing();
}

/**
 * @brief Draw the edited line and its measured width
 *
 * @param none
 * @return none
 */
static void draw_line(void) {
  Font f = GetFontDefault();
  DrawTextEx(f, line, (Vector2){20, 60}, (float)font_size, (float)spacing,
             MAROON);
  Vector2 size = MeasureTextEx(f, line, (float)font_size, (float)spacing);
  DrawText(TextFormat("width: %d px", (int)size.x), 20, 150, 16, DARKGRAY);
}

/**
 * @brief Draw the default font's texture atlas
 *
 * @param none
 * @return none
 */
static void draw_atlas(void) {
  Font f = GetFontDefault();
  float scale = 1.5f;
  DrawTextureEx(f.texture, (Vector2){590, 60}, 0.0f, scale, LIGHTGRAY);
  DrawText("default font atlas", 590,
           60 + (int)((float)f.texture.height * scale) + 4, 16, GRAY);
}

/**
 * @brief Draw the key hint
 *
 * @param none
 * @return none
 */
static void draw_hint(void) {
  DrawText("type   up/down: size   left/right: spacing   Del: clear", 10, 10,
           16, GRAY);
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
  draw_hint();
  draw_line();
  draw_atlas();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x06: Text");
  SetTargetFPS(60);
  edit_clear(line);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x06-text-and-fonts
make run
```

## Line by line

### `edit_clear`

```c
void edit_clear(char *line) { line[0] = '\0'; }
```

Writing a zero at index 0 makes the string empty. Nothing else needs clearing:
everything after the terminator is ignored. `char *line` is a pointer to the
first character; the function modifies the caller's buffer through it.

### `edit_len`

```c
int edit_len(const char *line) { return (int)strlen(line); }
```

`strlen` returns `size_t`, an unsigned type, and walks the string until the
terminator. Casting to `int` keeps arithmetic simple in this small program; for
strings longer than two billion characters the cast would be wrong, which is a
fair trade here. `const` promises not to modify the buffer.

### `edit_append`: the capacity check

```c
int len = edit_len(line);
if (len >= EDIT_MAX)
  return false;
line[len] = c;
line[len + 1] = '\0';
```

With `EDIT_MAX` equal to 64, legal lengths are `0..63` for the characters, and
the terminator lives at index 64. The check `len >= 64` refuses the write that
would put a character at index 64 and its terminator at 65 - one byte past the
buffer.

The two writes are ordered: put the character, then move the terminator one
step right. Forgetting the second write leaves the old terminator in place and
truncates the string; writing the character after the terminator corrupts the
buffer.

### `edit_backspace`

```c
int len = edit_len(line);
if (len > 0)
  line[len - 1] = '\0';
```

If the line is not empty, overwrite the last character with the terminator. The
length shrinks by one because `strlen` stops at the new zero. An empty line
stays empty.

### `GetCharPressed`

```c
int c;
while ((c = GetCharPressed()) > 0)
  edit_append(line, (char)c);
```

`GetCharPressed` returns the next typed codepoint, or `0` when the queue is
empty. It is a queue, not a single value: typing fast can deliver several
characters in one frame, so the `while` drains all of them. `IsKeyPressed`
would lose characters.

The cast `(char)c` is a known limitation: it keeps only the low 8 bits. ASCII
codepoints (0-127) survive; `é` (233) or `漢` (27721) are mangled. Storing UTF-8
properly is an exercise.

### `DrawTextEx` and `MeasureTextEx`

```c
DrawTextEx(f, line, (Vector2){20, 60}, (float)font_size, (float)spacing, MAROON);
Vector2 size = MeasureTextEx(f, line, (float)font_size, (float)spacing);
```

`DrawText` takes a size too, but it always uses the default font and picks the
letter spacing for you. `DrawTextEx` takes the font, the text, the position, the
size, the spacing and the tint, so this lesson can control all of them. `MeasureTextEx` runs the same layout without drawing and
returns the width and height in pixels - the number shown under the line. It is
what you need to center text:

```c
float x = (screen_w - size.x) / 2.0f;
```

`TextFormat` works like `printf`: `%d` is replaced by an integer, `%s` by a
string, `%f` by a float. It writes into one of four internal buffers and takes
them in turn, so a result stays valid for the next three calls and the fourth
overwrites it; copy the text if you need it longer.

### The atlas

`GetFontDefault()` returns raylib's built-in font. `f.texture` is its atlas
image, drawn scaled in the corner with `DrawTextureEx`. When you increase the
font size, you are scaling a bitmap that was drawn for one size - bigger looks
blockier. Real font scaling needs vector font data, which is why later lessons
load TTF fonts with `LoadFontEx`.

## Under the hood

- **The `Font` struct.** It contains `baseSize` (the size the atlas was designed
  for), `glyphCount`, `glyphPadding`, `texture`, `recs` (one source rectangle
  per glyph) and `glyphs` (codepoint, advance, offset per glyph).
- **Drawing text.** `DrawTextEx` walks the string, finds each glyph, emits a
  textured quad at the cursor, and advances by the glyph's advance plus spacing.
  Kerning adjusts the advance for specific pairs such as `AV`.
- **Measuring text.** `MeasureTextEx` performs the same walk and sums advances
  plus spacing, without touching the GPU.
- **Codepoints vs bytes.** `GetCharPressed` receives Unicode codepoints from
  GLFW's character callback, already decoded from the OS keyboard layout.
  `GetKeyPressed` gives raw key codes instead. A codepoint is a number up to
  0x10FFFF; UTF-8 stores it as 1-4 bytes. Our `char` buffer stores one byte per
  codepoint, which is correct only for ASCII.
- **The zero byte convention.** Every C string function takes only a pointer
  because the length is stored in the data, not next to it. That is why
  `strlen` is O(n) and why a missing terminator reads past the buffer.
- **Texture filtering.** The default font atlas is scaled with the same
  nearest/bilinear sampling as any texture; at large sizes you see the
  difference clearly.
- **Event queue.** Character events arrive between frames. `GetCharPressed`
  pops one per call from a queue that `PollInputEvents` filled during
  `EndDrawing`.

## Testing

`make test` runs `tests/edit_test.c` against the real `edit.c`:

- `edit_clear` leaves an empty string
- appends build `"ab"` in order
- filling to `EDIT_MAX` works, and one more character is refused
- the terminator stays at index `EDIT_MAX`
- backspace removes one character and stops at empty

The overflow test is the important one: it proves the buffer never grows past its capacity.

## Experiments and common mistakes

- **Forgetting the terminator.** The string runs into whatever bytes follow. `edit_append` writes it every time.
- **Off-by-one buffer.** `char line[EDIT_MAX]` cannot hold 64 characters plus the zero. Size is `EDIT_MAX + 1`.
- **`sizeof` on a pointer.** `sizeof(line)` inside a function taking `char *line` is the pointer size (8), not the buffer size. Pass the capacity or define it in the header.
- **Using `strlen` in the loop condition.** It rescans the string every iteration; compute it once.
- **Storing a codepoint in a `char`.** Values above 127 are truncated. Use UTF-8 or a `uint32_t` buffer.
- **Keeping a `TextFormat` result.** The fourth call after it reuses the same buffer.
- **Using a letter as a command key.** This program takes typed text, so `R` for
  clear would erase the line every time you type an r. Commands need keys that
  type nothing, such as `Delete`.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Typing `Robert` shows all six letters.
- The line stops growing after `EDIT_MAX` characters.
- `Up` raises the measured width; `Right` raises it too, by adding spacing.
- `make test` finishes without an assertion message.

## Exercises

1. Ignore codepoints above 127 instead of truncating them, and say what changes.
2. Store the line as UTF-8: encode `c` with 1-4 bytes and keep `EDIT_MAX` as a byte limit.
3. Draw a caret after the text using `MeasureTextEx`.
4. Wrap the text into lines that fit the window width.
5. Highlight the atlas rectangle of the last typed character. The glyph table in
   `Font` maps codepoints to rectangles.
6. Draw one character with `DrawTextCodepoint` at a chosen position.
7. Change the size and spacing limits and watch the measured width respond.
8. Load a TTF with `LoadFontEx` and compare its glyphs to the default font.

## Answers

1. Add `if (c < 128)` before `edit_append`. Now `é` adds nothing. Before, its codepoint 233 was cut to one byte that is not valid UTF-8, so a wrong character appeared.
2. `CodepointToUTF8(c, &size)` gives the bytes. Append all of them or none, or the line can end in half a character. Backspace must then remove a whole character: skip back over bytes of the form `10xxxxxx`.
3. Measure the line and draw a thin rectangle at `20 + size.x`. Show it only while `(int)(GetTime() * 2) % 2` is 0 and it blinks.
4. Add words one at a time. When the measured width passes the limit, start a new line with the last word.
5. `GetGlyphAtlasRec(font, codepoint)` returns the rectangle. Multiply it by the atlas scale of 1.5 and add the atlas position.
6. `DrawTextCodepoint(GetFontDefault(), 'A', (Vector2){20, 200}, 40, MAROON)`.
7. The width grows evenly with the size. Spacing is added between letters, so one more pixel of spacing adds one pixel per gap.
8. The default font is a small bitmap and gets blocky when enlarged. A TTF is drawn into an atlas at the size you ask for, so it stays smooth near that size.

## What you learned

- A C string is a char array ending in `'\0'`; length and capacity differ by one.
- Buffers need a capacity check before every write.
- A font is an atlas plus a glyph table; drawing text emits one textured quad per glyph.
- Measuring text uses the same layout as drawing it, without the GPU.
- `GetCharPressed` is a queue of codepoints, drained every frame.
- Casting codepoints to `char` works for ASCII and breaks for everything else.

## Next

[Lesson 0x07 - Textures and Images](chapter-0x07-textures-and-images.md): loading
images, drawing textures, and the texture atlas behind everything we have drawn
so far.
