# Lesson 0x2A - Text Input

> **Before you start:** [Lesson 0x29 - Camera System](chapter-0x29-camera-system.md)
>
> **Goal:** build an editable text buffer with a cursor - insert at the cursor, backspace and delete, home/end - and wire it to the keyboard in a live input field that keeps a history of submitted lines.
>
> **Files:** [`lessons/0x2A-text-input/`](../lessons/0x2A-text-input/)

Controls: type to edit, `Backspace`/`Delete`, arrow keys move, `Home`/`End`, `Enter` submits, `Esc` exits.

By the end you will be able to explain the buffer invariant, how insertion shifts bytes, why backspace and delete differ, how raylib separates typed characters from key presses, and how the caret knows where to blink.

## What you need

- Lesson `0x29` finished
- `clang-format` for the format check

## What text input needs

A text field is a tiny editor. It needs:

- a **buffer** holding the characters
- a **length** and a **cursor** position
- **editing**: insert, backspace, delete
- **navigation**: left, right, home, end
- a source of **characters** (typing) and **keys** (control)
- a **caret** drawn at the cursor

Two kinds of keyboard input, handled differently:

```c
GetCharPressed()   // the typed character, already decoded: 'a', 'Z', ' '
IsKeyPressed(key)  // the physical key: KEY_LEFT, KEY_BACKSPACE, KEY_ENTER
```

Typing produces characters; control keys produce key events. A text field drains both. `GetCharPressed` is a queue because several characters can arrive in one frame, while the key checks are level queries for the frame.

## The buffer

```c
typedef struct {
  char chars[TEXT_MAX + 1]; // Text, always terminated.
  int len;                 // Characters used.
  int cursor;              // Position 0..len.
} text_t;
```

The invariant is the contract for every function:

```
chars[len] == '\0'
0 <= cursor <= len
len == strlen(chars)
```

Keeping `len` means no `strlen` in the hot path, and keeping `cursor` means editing knows where to work. Every operation must restore the invariant, and the tests check it after each.

```
"abc" with cursor 1:

index:   0    1    2    3
       +----+----+----+----+
       | a  | b  | c  | \0 |
       +----+----+----+----+
              ^
            cursor
```

## Insert shifts right

To insert `b` at cursor 1 in `"ac"`:

```
before: [ a ][ c ][ \0 ]
                ^ cursor 1

move the tail (including the terminator) one byte right:
        [ a ][ ? ][ c ][ \0 ]

write b at the cursor, advance:
        [ a ][ b ][ c ][ \0 ]
                     ^ cursor 2
```

`memmove` handles overlapping regions - `memcpy` would not. The count is `len - cursor + 1` bytes: the tail plus the terminator.

Backspace is the mirror: move the tail one byte left, then decrement both cursor and length. Delete is the same but keeps the cursor: move the tail after the cursor.

```
backspace at cursor 1:  remove chars[0] -> "bc", cursor 0
delete    at cursor 1:  remove chars[1] -> "ac", cursor 1
```

## Bounded by design

`TEXT_MAX` is 64. Insert checks `len >= TEXT_MAX` and refuses, so the buffer can never overflow its array - the same capacity discipline as every buffer in this book. The alternative (dynamic strings) trades a fixed limit for allocation and lifetime questions.

## The caret

Two details make a caret look right:

- **Position:** the width of the text *before* the cursor. `MeasureText` on that prefix, added to the field origin.
- **Blink:** `fmodf(GetTime(), 1.0f) < 0.5f` - on for half a second, off for half.

The prefix is measured by copying the first `cursor` characters into a temporary and terminating it - `MeasureText` expects a C string.

## History

Submitted lines go into a ring of fixed strings:

```c
snprintf(history[submitted % HISTORY_MAX], TEXT_MAX + 1, "%s", field.chars);
++submitted;
```

`submitted` counts forever; the slot wraps. Drawing shows the newest `min(submitted, HISTORY_MAX)` entries, mapped back to physical slots with `(submitted - shown + i) % HISTORY_MAX` - the ring indexing from `0x13`.

## New words

| Word | Meaning |
| --- | --- |
| buffer | fixed array holding the text |
| cursor | edit position, 0..len |
| invariant | condition every operation must preserve |
| insert | write a character and shift the tail right |
| backspace | remove the character before the cursor |
| delete | remove the character at the cursor |
| memmove | overlap-safe byte copy |
| key repeat | repeated events while a key is held |
| caret | the blinking cursor drawn on screen |
| prefix | the text before the cursor |
| IME | input method editor for complex scripts |

## The code

```
src/
  main.c      <- entry point
  game.c      <- input field, caret and history
  game.h
  text.c      <- the editable buffer
  text.h
tests/
  text_test.c <- init, insert, middle, full, backspace, delete, cursor,
                 home/end, set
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
// src/text.h
#ifndef TEXT_H
#define TEXT_H

#include <stdbool.h>

// Maximum characters, not counting the terminator.
#define TEXT_MAX 64

/**
 * @brief A bounded string with a cursor
 */
typedef struct {
  char chars[TEXT_MAX + 1]; // Text, always terminated.
  int len;                  // Characters used.
  int cursor;               // Position 0..len.
} text_t;

/**
 * @brief Empty the text
 *
 * @param t text
 * @return none
 */
void text_init(text_t *t);

/**
 * @brief Insert one character at the cursor
 *
 * @param t text
 * @param c character
 * @return false when full
 */
bool text_insert(text_t *t, char c);

/**
 * @brief Remove the character before the cursor
 *
 * @param t text
 * @return false when the cursor is at the start
 */
bool text_backspace(text_t *t);

/**
 * @brief Remove the character at the cursor
 *
 * @param t text
 * @return false when the cursor is at the end
 */
bool text_delete(text_t *t);

/**
 * @brief Move the cursor one left
 *
 * @param t text
 * @return none
 */
void text_left(text_t *t);

/**
 * @brief Move the cursor one right
 *
 * @param t text
 * @return none
 */
void text_right(text_t *t);

/**
 * @brief Move the cursor to the start
 *
 * @param t text
 * @return none
 */
void text_home(text_t *t);

/**
 * @brief Move the cursor to the end
 *
 * @param t text
 * @return none
 */
void text_end(text_t *t);

/**
 * @brief Replace the text, truncating to TEXT_MAX
 *
 * @param t text
 * @param s source string
 * @return none
 */
void text_set(text_t *t, const char *s);

#endif // TEXT_H
```

```c
// src/text.c
#include "text.h"
#include <stdio.h>
#include <string.h>

void text_init(text_t *t) {
  t->chars[0] = '\0';
  t->len = 0;
  t->cursor = 0;
}

bool text_insert(text_t *t, char c) {
  if (t->len >= TEXT_MAX)
    return false;
  memmove(t->chars + t->cursor + 1, t->chars + t->cursor,
          (size_t)(t->len - t->cursor + 1));
  t->chars[t->cursor++] = c, ++t->len;
  return true;
}

bool text_backspace(text_t *t) {
  if (t->cursor == 0)
    return false;
  memmove(t->chars + t->cursor - 1, t->chars + t->cursor,
          (size_t)(t->len - t->cursor + 1));
  --t->cursor, --t->len;
  return true;
}

bool text_delete(text_t *t) {
  if (t->cursor >= t->len)
    return false;
  memmove(t->chars + t->cursor, t->chars + t->cursor + 1,
          (size_t)(t->len - t->cursor));
  --t->len;
  return true;
}

void text_left(text_t *t) {
  if (t->cursor > 0)
    --t->cursor;
}

void text_right(text_t *t) {
  if (t->cursor < t->len)
    ++t->cursor;
}

void text_home(text_t *t) { t->cursor = 0; }

void text_end(text_t *t) { t->cursor = t->len; }

void text_set(text_t *t, const char *s) {
  snprintf(t->chars, TEXT_MAX + 1, "%s", s);
  t->len = (int)strlen(t->chars);
  t->cursor = t->len;
}
```

```c
// src/game.c
#include "game.h"
#include "text.h"
#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Submitted lines kept.
#define HISTORY_MAX 8
// Field geometry in pixels.
#define FIELD_X 40
#define FIELD_Y 80
#define FIELD_W 400
#define FIELD_H 30
// Text size and padding.
#define TXT_SIZE 18
#define PAD 6

// Line being edited.
static text_t field;
// Submitted lines, used as a ring.
static char history[HISTORY_MAX][TEXT_MAX + 1];
// Lines submitted so far.
static int submitted;

/**
 * @brief Width of the text before the cursor
 *
 * @param t text
 * @param size font size
 * @return width in pixels
 */
static float prefix_width(const text_t *t, int size) {
  char tmp[TEXT_MAX + 1];
  memcpy(tmp, t->chars, (size_t)t->cursor);
  tmp[t->cursor] = '\0';
  return MeasureText(tmp, size);
}

/**
 * @brief Store the field in history and clear it
 *
 * @param none
 * @return none
 */
static void submit(void) {
  if (field.len == 0)
    return;
  snprintf(history[submitted % HISTORY_MAX], TEXT_MAX + 1, "%s", field.chars);
  ++submitted;
  text_init(&field);
}

/**
 * @brief Append typed characters
 *
 * @param none
 * @return none
 */
static void update_typing(void) {
  int c;
  while ((c = GetCharPressed()) > 0)
    if (c >= 32 && c < 127)
      text_insert(&field, (char)c);
}

/**
 * @brief Handle backspace and delete
 *
 * @param none
 * @return none
 */
static void update_edit(void) {
  if (IsKeyPressed(KEY_BACKSPACE))
    text_backspace(&field);
  if (IsKeyPressed(KEY_DELETE))
    text_delete(&field);
}

/**
 * @brief Handle the cursor keys through a table
 *
 * @param none
 * @return none
 */
static void update_cursor(void) {
  static const int KEYS[] = {KEY_LEFT, KEY_RIGHT, KEY_HOME, KEY_END};
  typedef void (*move_fn)(text_t *);
  static const move_fn MOVES[] = {text_left, text_right, text_home, text_end};
  for (int i = 0; i < 4; ++i)
    if (IsKeyPressed(KEYS[i]))
      MOVES[i](&field);
}

/**
 * @brief Read every input for one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_typing();
  update_edit();
  update_cursor();
  if (IsKeyPressed(KEY_ENTER))
    submit();
}

/**
 * @brief Draw the blinking caret
 *
 * @param none
 * @return none
 */
static void draw_caret(void) {
  if (fmodf(GetTime(), 1.0f) >= 0.5f)
    return;
  int cx = FIELD_X + PAD + (int)prefix_width(&field, TXT_SIZE);
  DrawLine(cx, FIELD_Y + 4, cx, FIELD_Y + FIELD_H - 4, MAROON);
}

/**
 * @brief Draw the field, its text and the blinking caret
 *
 * @param none
 * @return none
 */
static void draw_field(void) {
  DrawRectangle(FIELD_X, FIELD_Y, FIELD_W, FIELD_H, LIGHTGRAY);
  DrawRectangleLines(FIELD_X, FIELD_Y, FIELD_W, FIELD_H, DARKGRAY);
  DrawText(field.chars, FIELD_X + PAD, FIELD_Y + PAD, TXT_SIZE, DARKGRAY);
  draw_caret();
}

/**
 * @brief Draw the submitted lines, newest last
 *
 * @param none
 * @return none
 */
static void draw_history(void) {
  int shown = submitted < HISTORY_MAX ? submitted : HISTORY_MAX;
  for (int i = 0; i < shown; ++i) {
    int slot = (submitted - shown + i) % HISTORY_MAX;
    DrawText(history[slot], 40, 140 + i * 22, 18, GRAY);
  }
}

/**
 * @brief Draw the length, cursor and key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("len %d  cursor %d", field.len, field.cursor), 40, 50, 16,
           DARKGRAY);
  DrawText("type  backspace/delete  arrows move  Enter submits  Esc quits", 40,
           320, 16, GRAY);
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
  draw_field();
  draw_history();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x2A: Text Input");
  text_init(&field);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x2A-text-input
make run
```

Type a word, move the cursor with the arrows, edit in the middle, press Enter: the line drops into the history and the field clears.

## Line by line

### `text_init`

Terminator, length, cursor - the empty state satisfies the invariant.

### `text_insert`

```c
if (t->len >= TEXT_MAX)
  return false;
memmove(t->chars + t->cursor + 1, t->chars + t->cursor,
        (size_t)(t->len - t->cursor + 1));
t->chars[t->cursor++] = c, ++t->len;
```

Capacity check, shift the tail (including the terminator) right, write the character, advance cursor and length. The `+ 1` in the length is the terminator - forgetting it drops the final NUL and the string runs into garbage.

### `text_backspace` and `text_delete`

Both shift the tail left by one and decrement the length. Backspace also moves the cursor left because the character removed was before it. The guards (`cursor == 0`, `cursor >= len`) make them no-ops at the ends instead of underflowing.

### `text_left` / `text_right`

Clamped moves: the cursor never leaves `0..len`.

### `text_home` / `text_end`

Direct assignments to the ends.

### `text_set`

Bounded copy with `snprintf`, then recompute length and put the cursor at the end. `snprintf` guarantees termination even when truncating.

### `game.c`

`prefix_width` measures the text up to the cursor by copying and terminating a prefix. `submit` stores the line in the ring and clears the field. `update_typing` drains the character queue, filtering to printable ASCII; `update_edit` handles backspace/delete; `update_cursor` uses parallel tables of keys and function pointers to dispatch moves - adding a key is one entry. `update` runs all of it and submits on Enter.

`draw_field` paints the box, the text and the caret; `draw_history` maps the ring to display order.

## Under the hood

- **Characters vs keys.** `GetCharPressed` gives Unicode codepoints after keyboard-layout translation; `IsKeyPressed` gives physical key codes. Text needs both: characters for content, keys for editing.
- **UTF-8.** Our buffer stores one byte per codepoint, correct only for ASCII. A real field stores UTF-8 and the cursor counts bytes or codepoints - moving one byte into a multibyte character breaks it. Handling this means decoding: an exercise.
- **IME.** Chinese, Japanese and Korean input goes through composition: the OS shows candidate text, and the field receives the committed string. raylib exposes some of this through `GetCharPressed`, but full IME support is a platform feature.
- **Key repeat.** Holding a key produces repeated events from the OS. Editing usually honors repeat; the caret blink uses time, not frames.
- **Selection and clipboard.** A full field adds anchor/cursor pairs for selection, copy/paste through `SetClipboardText`/`GetClipboardText`, and drag selection.
- **Undo.** Every edit is a small diff; an undo stack stores them. Our buffer has no undo.
- **memmove vs memcpy.** Shifting a string overlaps source and destination; `memcpy` has undefined behavior there, `memmove` handles direction.
- **Focus.** In a full UI the field is one widget from `0x27`: hot/active decides who receives keys, and the caret only blinks when focused.
- **Rendering metrics.** `MeasureText` uses the default font's advances. Proportional fonts mean the caret position must be measured, never computed as `cursor * char_width`.
- **Bounded vs dynamic.** Fixed `TEXT_MAX` keeps ownership trivial; a dynamic string needs growth and freeing, like `0x10`.

## Testing

`make test` runs `tests/text_test.c` against the real `text.c`:

- init is empty
- appending at the end builds a string
- inserting in the middle shifts the tail
- the buffer stops at `TEXT_MAX`
- backspace is a no-op at the start and joins elsewhere
- delete is a no-op at the end and removes elsewhere
- cursor moves stop at both ends
- home/end jump to the ends
- set truncates and ends with the cursor at the end

A `check` helper asserts the invariant (`len == strlen`, `0 <= cursor <= len`) after operations - the tests check the contract, not only the examples.

## Common mistakes

- **Forgetting the terminator in the memmove length.** The string loses its end.
- **Using memcpy for the shift.** Overlap is undefined.
- **Cursor out of range.** Every move must clamp.
- **Backspace and delete confused.** Before the cursor versus at it.
- **Off-by-one in the capacity.** `TEXT_MAX` characters plus the terminator need `TEXT_MAX + 1` bytes.
- **Caret at `cursor * glyph_width`.** Wrong for proportional fonts.
- **Assuming ASCII.** One byte per codepoint breaks multibyte input.
- **Not draining the character queue.** Fast typing drops characters.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Type `helo`, press Left once, type `l`: the field shows `hello`.
- `Home` and `End` jump to both ends, and `Backspace` at the start does nothing.
- `Enter` moves the line into the history and empties the field.
- The HUD never shows a `len` above 64, however long you type.

## Exercises

1. Store UTF-8 and move the cursor by codepoint.
2. Add selection with shift plus arrows and replace-on-type.
3. Add copy and paste through the clipboard.
4. Add an undo stack for edits.
5. Add word-left and word-right movement on spaces.
6. Add a visible caret that follows the selected font size.
7. Integrate the field with the hot/active focus from `0x27`.
8. Add a key-repeat timer for held backspace.

## Answers

1. In UTF-8 the bytes after the first one of a character have the form `10xxxxxx`. To go left, step back until `(c & 0xC0) != 0x80`. Insert all bytes of a character or none: `é` takes 2 bytes, most emoji take 4.
2. Store an `anchor` next to the cursor. Shift plus an arrow moves the cursor and leaves the anchor. The selection is everything between them. Typing deletes that range first and then inserts.
3. `SetClipboardText` takes the selected part; copy it to a buffer with a `\0` at the end first. For paste, feed `GetClipboardText()` through `text_insert` one character at a time, and skip line breaks.
4. The simplest version keeps a ring of whole copies: `text_t` is under 80 bytes, so 100 copies are under 8 KB. Push one before every edit. Undo copies the last one back.
5. Going left: skip spaces, then skip letters, until the cursor stands at the start of a word. From the end of `one two` it stops before `two`, and the next press stops before `one`.
6. The caret is already placed with `MeasureText` on the part before the cursor. Pass the chosen size to it and make the line as tall as that size, and the caret follows.
7. Give the field an id. A click makes it active, a click elsewhere or `Enter` makes it inactive. Read `GetCharPressed` only while it is active, so two fields never receive the same letter.
8. raylib offers `IsKeyPressedRepeat`. By hand: on the press, delete once and start a timer at -0.4 seconds; while the key is held add `dt`, and each time it passes 0.05, delete and subtract 0.05.

## What you learned

- A text buffer is chars plus length plus cursor, with an invariant every operation preserves.
- Insert and delete shift the tail with `memmove`; backspace also moves the cursor.
- Capacity checks keep the buffer bounded.
- Typed characters and control keys come from different raylib sources and both are needed.
- The caret position comes from measuring the prefix, and it blinks with time.
- Parallel key/function tables dispatch editing actions.
- ASCII-only storage is the main limitation of this field.

## Next

[Lesson 0x2B - Event Queue](chapter-0x2B-event-queue.md): decoupling producers and consumers with a bounded queue of events.
