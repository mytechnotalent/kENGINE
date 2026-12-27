# Lesson 0x12 - Files and Strings

> **Before you start:** [Lesson 0x11 - Hash Maps](chapter-0x11-hash-maps.md)
>
> **Goal:** read real data from disk, parse it safely, and display it. You will learn what a file is, how C's standard I/O works, how strings are handled without overrunning buffers, and how to split text into lines in place.
>
> **Files:** [`lessons/0x12-files-and-strings/`](../lessons/0x12-files-and-strings/)

Controls: `Up`/`Down` scroll, `R` reloads, `Esc` exits.

By the end you will be able to explain what `FILE *` is, why buffers need a
capacity, how `strlen` and `strchr` work, why `memmove` exists, what in-place
parsing means, and why `"rb"` is not the same as `"r"`.

## What you need

- Lesson `0x11` finished
- `clang-format` for the format check

## What is a file

A file is a named sequence of bytes on disk. Nothing more is promised: the operating system hands you bytes in order and lets you write bytes back. It does not know whether they are text, an image or a compiled program - that interpretation is entirely the program's job.

A **text file** is bytes interpreted as characters. On most Unix systems a line ends with `\n` (byte 10). Windows text often ends lines with `\r\n` (13 then 10), which is why trimming is not optional when parsing text from anywhere.

Most text today is **UTF-8**: ASCII characters are one byte, and other Unicode characters are two to four bytes. A C string does not care - it is bytes ending in zero - but functions like `strlen` count bytes, not visible characters.

## C's standard I/O

C talks to files through `FILE *`, an opaque handle - you never see its fields, only pass it to functions:

```c
FILE *f = fopen("assets/sample.log", "rb"); // open for reading, binary
char buf[256];
size_t n = fread(buf, 1, sizeof(buf), f);    // read up to 256 bytes
fclose(f);                                  // release the handle
```

| Function | Job |
| --- | --- |
| `fopen` | open a file, return `FILE *` or `NULL` |
| `fread` | read bytes into a buffer, return how many |
| `fwrite` | write bytes from a buffer |
| `fclose` | flush and release |
| `fseek` / `ftell` | move to a position / ask the position |
| `fgets` | read one line into a buffer |
| `ferror` / `feof` | ask why a read stopped |

Modes matter: `"r"` reads text, `"w"` writes text, `"rb"` and `"wb"` read and write binary. On Windows, text mode translates `\r\n` to `\n` on read and back on write; binary mode does no translation. Byte counts and exact contents require binary mode, so this lesson always uses `"rb"` and `"wb"`.

Every successful `fopen` needs exactly one `fclose`. Forgetting it leaks a file descriptor, and buffered writes may never reach the disk.

## Bounded buffers

The dangerous classic is:

```c
char buf[256];
fgets(buf, 256, f);   // ok: size given
strcpy(dest, buf);   // dangerous: dest may be smaller
```

Every buffer has a **capacity**. A function that writes into a buffer must know it, or it will write past the end. This lesson's helpers all take `cap` and follow the same rule as `0x03`'s entities and `0x0F`'s arena: check before writing.

```c
int file_read(const char *path, char *buf, int cap) {
  FILE *f = cap > 0 ? fopen(path, "rb") : NULL;
  ...
  int n = (int)fread(buf, 1, (size_t)cap - 1, f);
  buf[n] = '\0';
  ...
}
```

It reads at most `cap - 1` bytes, leaving one for the terminator. If the file is larger, the result is truncated - a defined, documented outcome rather than a crash.

## Strings, briefly

A C string is a `char` array ending in a zero byte:

```
"ok" -> | o | k | \0 |
```

- `strlen(s)` counts until the zero. O(n), and it trusts the terminator.
- `strchr(s, c)` returns a pointer to the first `c`, or `NULL`. It returns a pointer *into* the string, not a copy.
- `strncmp(a, b, n)` compares at most `n` bytes - how the log viewer recognizes `ERROR`.
- `isspace(c)` is true for space, tab, newline, carriage return and a few others.
- `memmove(dst, src, n)` copies bytes and is safe when the regions overlap; `memcpy` is not.

## In-place parsing

The log file is read into one big buffer. Splitting it into lines does not allocate anything: it walks the buffer, replaces each `\n` with `\0`, and stores pointers to the starts.

```
before: "INFO a\nWARN b\n"
         ^       ^
after:  "INFO a\0WARN b\0"
         ^       ^
lines[0] = "INFO a"
lines[1] = "WARN b"
```

The buffer owns the characters; the line array owns addresses inside it. Editing a line edits the buffer. That is cheap and simple, and it means the buffer must outlive the lines.

## The demo

`assets/sample.log` is a pretend engine log. The viewer reads it, splits it,
trims each line, colors lines by their first word, and lets you scroll. `R`
reloads the file, which is how you edit the log in another window and see the
change.

If the file is missing, the viewer shows an error line instead of crashing.

## New words

| Word | Meaning |
| --- | --- |
| file | a named sequence of bytes |
| FILE | C's opaque file handle |
| file descriptor | the OS number behind a FILE |
| binary mode | no newline translation |
| fread / fwrite | bulk byte input / output |
| capacity | maximum bytes a buffer can hold |
| truncation | stopping at capacity instead of overflowing |
| terminator | the `'\0'` ending a C string |
| in-place | modifying the input instead of copying |
| memmove | overlap-safe byte copy |
| whitespace | spaces, tabs, newlines and friends |
| UTF-8 | variable-length character encoding |

## The code

```
src/
  main.c      <- entry point
  game.c      <- log viewer
  game.h
  textfile.c  <- bounded file and string helpers
  textfile.h
tests/
  textfile_test.c <- roundtrip, missing, truncate, lines, trim
assets/
  sample.log  <- the file being displayed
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
// src/textfile.h
#ifndef TEXTFILE_H
#define TEXTFILE_H

#include <stdbool.h>

/**
 * @brief Read a file into a bounded buffer
 *
 * @param path file path
 * @param buf destination, always terminated on success
 * @param cap buffer capacity in bytes
 * @return bytes read, or -1 when cap is not positive or the file will not open
 */
int file_read(const char *path, char *buf, int cap);

/**
 * @brief Write a string to a file
 *
 * @param path file path
 * @param text text to write
 * @return true when every byte reached the file, false on a full disk
 */
bool file_write(const char *path, const char *text);

/**
 * @brief Split text into trimmed lines in place
 *
 * @param text mutable text, modified
 * @param lines receives the line pointers
 * @param max maximum number of lines
 * @return number of lines stored
 */
int text_lines(char *text, char **lines, int max);

/**
 * @brief Trim whitespace from both ends in place
 *
 * @param s mutable string
 * @return none
 */
void text_trim(char *s);

#endif // TEXTFILE_H
```

```c
// src/textfile.c
#include "textfile.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

int file_read(const char *path, char *buf, int cap) {
  FILE *f = cap > 0 ? fopen(path, "rb") : NULL;
  if (!f)
    return -1;
  int n = (int)fread(buf, 1, (size_t)cap - 1, f);
  buf[n] = '\0', fclose(f);
  return n;
}

bool file_write(const char *path, const char *text) {
  FILE *f = fopen(path, "wb");
  if (!f)
    return false;
  size_t n = strlen(text);
  bool ok = fwrite(text, 1, n, f) == n;
  return fclose(f) == 0 && ok;
}

/**
 * @brief Trim leading whitespace in place
 *
 * @param s mutable string
 * @return none
 */
static void trim_left(char *s) {
  int n = 0;
  while (isspace((unsigned char)s[n]))
    ++n;
  if (n > 0)
    memmove(s, s + n, strlen(s + n) + 1);
}

void text_trim(char *s) {
  int len = (int)strlen(s);
  while (len > 0 && isspace((unsigned char)s[len - 1]))
    s[--len] = '\0';
  trim_left(s);
}

/**
 * @brief Cut one line and prepare the next
 *
 * @param p start of the line
 * @return start of the next line, or NULL at the end
 */
static char *cut_line(char *p) {
  char *end = strchr(p, '\n');
  if (end)
    *end = '\0';
  text_trim(p);
  return end ? end + 1 : NULL;
}

int text_lines(char *text, char **lines, int max) {
  int n = 0;
  char *p = text;
  while (n < max && p && *p)
    lines[n++] = p, p = cut_line(p);
  return n;
}
```

```c
// src/game.c
#include "game.h"
#include "textfile.h"
#include "raylib.h"
#include <stdio.h>
#include <string.h>

// Log file, relative to the lesson folder.
#define LOG_PATH "assets/sample.log"
// Maximum text size in bytes.
#define TEXT_MAX 16384
// Maximum lines kept.
#define LINES_MAX 512
// Lines that fit on screen.
#define VISIBLE 17

// Whole file contents.
static char text[TEXT_MAX];
// Line starts inside text.
static char *lines[LINES_MAX];
// Number of lines.
static int line_count;
// First visible line.
static int scroll;

/**
 * @brief Read the log and split it into lines
 *
 * @param none
 * @return none
 */
static void load(void) {
  if (file_read(LOG_PATH, text, sizeof(text)) < 0)
    snprintf(text, sizeof(text), "ERROR cannot read %s", LOG_PATH);
  line_count = text_lines(text, lines, LINES_MAX);
  scroll = 0;
}

/**
 * @brief Scroll and reload
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_DOWN) && scroll < line_count - VISIBLE)
    ++scroll;
  if (IsKeyPressed(KEY_UP) && scroll > 0)
    --scroll;
  if (IsKeyPressed(KEY_R))
    load();
}

/**
 * @brief Color for a log line
 *
 * @param l line text
 * @return red for errors, orange for warnings, gray otherwise
 */
static Color line_color(const char *l) {
  if (strncmp(l, "ERROR", 5) == 0)
    return RED;
  if (strncmp(l, "WARN", 4) == 0)
    return ORANGE;
  return DARKGRAY;
}

/**
 * @brief Draw the visible lines
 *
 * @param none
 * @return none
 */
static void draw_lines(void) {
  for (int i = 0; i < VISIBLE && scroll + i < line_count; ++i) {
    const char *l = lines[scroll + i];
    DrawText(TextFormat("%03d %s", scroll + i, l), 10, 60 + i * 20, 16,
             line_color(l));
  }
}

/**
 * @brief Draw the file statistics and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("%s   lines: %d   top: %d", LOG_PATH, line_count, scroll),
           10, 10, 16, DARKGRAY);
  DrawText("up/down: scroll   R: reload   Esc: quit", 10, 30, 16, GRAY);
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
  draw_lines();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x12: Files");
  SetTargetFPS(60);
  load();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x12-files-and-strings
make run
```

The path is relative to the current directory, so run it from the lesson folder (as `make run` does). From elsewhere, the log is not found and the viewer shows an error line.

## Line by line

### `file_read`

```c
FILE *f = cap > 0 ? fopen(path, "rb") : NULL;
if (!f)
  return -1;
int n = (int)fread(buf, 1, (size_t)cap - 1, f);
buf[n] = '\0', fclose(f);
return n;
```

Open binary. If `fopen` fails it returns `NULL`, and `-1` reports that to the caller. A buffer with no room at all (`cap` of 0 or less) is refused the same way, without opening anything: there would be no byte left for the terminator. `fread(buf, 1, cap - 1, f)` asks for `cap - 1` items of size 1, so the return value is a byte count. `(size_t)cap - 1` is computed unsigned: if `cap` were 0, it would wrap to 18446744073709551615, and `fread` would happily overrun the buffer. That is why the first line checks.

The terminator is written at `buf[n]` - inside the buffer, because `n <= cap - 1`. Then the handle is closed. `n` is the number of bytes actually read: fewer than requested at end of file, and the file may be larger than the buffer (truncation).

Why not ask the file size first? That needs `fseek`/`ftell`, is wrong for pipes and devices, and still needs the capacity check. Bounded reading is simpler and always safe.

### `file_write`

```c
FILE *f = fopen(path, "wb");
if (!f)
  return false;
size_t n = strlen(text);
bool ok = fwrite(text, 1, n, f) == n;
return fclose(f) == 0 && ok;
```

Open binary for writing (truncates an existing file). `fwrite` returns how many items it wrote; comparing to `n` detects a short write (disk full, for example). `fclose` returns 0 on success, and its answer matters as much as `fwrite`'s. A small text may only have reached a buffer in memory, and it is `fclose` that sends it to the disk. If the disk is full, that is where you find out. Note the order: `fclose(f) == 0 && ok` always closes the file, while `ok && fclose(f) == 0` would skip closing after a short write.

### `trim_left`

```c
int n = 0;
while (isspace((unsigned char)s[n]))
  ++n;
if (n > 0)
  memmove(s, s + n, strlen(s + n) + 1);
```

Count leading whitespace. If any, slide the rest of the string (including its terminator, hence `+ 1`) left by `n` bytes. `memmove` handles the overlap; `memcpy` would be undefined here.

`(unsigned char)` before `isspace` is required: `isspace` is defined for unsigned char values or EOF, and a signed `char` above 127 is negative.

### `text_trim`

```c
int len = (int)strlen(s);
while (len > 0 && isspace((unsigned char)s[len - 1]))
  s[--len] = '\0';
trim_left(s);
```

Walk backwards from the length, replacing trailing whitespace with terminators, then trim the front. The result is a shorter string inside the same buffer.

### `cut_line`

```c
char *end = strchr(p, '\n');
if (end)
  *end = '\0';
text_trim(p);
return end ? end + 1 : NULL;
```

`strchr` finds the newline and returns a pointer to it. Writing `'\0'` there ends the line in place. Then trim it. Return the address after the newline as the start of the next line, or `NULL` when this was the last line.

One subtlety: `end + 1` points into the same buffer, one past the terminator we wrote. That is the next line's first character.

### `text_lines`

```c
int n = 0;
char *p = text;
while (n < max && p && *p)
  lines[n++] = p, p = cut_line(p);
return n;
```

Three conditions: room for another line, a valid pointer, and a non-empty remaining string. Store the line start, then advance. The buffer is modified, and `lines` holds pointers into it - both facts are in the header's `@param` note.

Empty text gives 0 lines. A trailing newline gives a final empty segment that the `*p` check skips.

### The game

`text`, `lines`, `line_count` and `scroll` are the entire viewer state. `text` owns the characters; `lines` owns addresses inside it.

`load` reads, falls back to an error message, splits and resets the scroll. Note the order: the fallback is written into the same buffer before splitting, so both cases look identical afterwards.

`update` scrolls within bounds: `scroll < line_count - VISIBLE` prevents scrolling past the end, `scroll > 0` prevents going negative. With fewer than `VISIBLE` lines, `line_count - VISIBLE` is negative and no scrolling happens.

`line_color` uses `strncmp` to check prefixes without modifying the line. `draw_lines` prints the visible window with a line number, and `%03d` pads the index to three digits.

## Under the hood

- **`FILE` is a stdio struct**, not the OS handle. It wraps a file descriptor plus an internal buffer, position and error flags. `fread` usually reads a large chunk into that buffer and copies out what you asked for.
- **Buffering** is why `fclose` matters: a `fwrite` may only have touched the user-space buffer. `fflush` forces it out early.
- **Short reads.** `fread` returns fewer items at end of file or on error. Distinguish with `feof` and `ferror`. Our helper treats both as "end".
- **Binary vs text mode.** On Windows, `"r"` translates CRLF to LF, changing byte counts. `"rb"` gives exactly what is on disk - essential for lengths, hashes and formats.
- **Strings are views.** `strchr` returns a pointer inside the original; assigning to `*end` edits the original. There is no copy.
- **Overlap.** `memmove` checks direction and copies accordingly; `memcpy` assumes no overlap and may corrupt otherwise.
- **`isspace` and locale.** It depends on the current locale and requires unsigned char or EOF. Casting is the portable habit.
- **Path handling.** Relative paths resolve from the process's current working directory, not from where the binary lives. That is why `make run` works and double-clicking the binary elsewhere may not.
- **Error style.** This lesson returns sentinels (`-1`, `false`). A bigger engine often uses an error enum or `errno` plus `perror`, and logs the failure at the boundary.
- **Untrusted input.** Any size coming from a file must be checked against the destination capacity before use. `strcpy`, `strcat` and `sprintf` are how overflows happen; `snprintf` and explicit lengths are the habit.

## Testing

`make test` runs `tests/textfile_test.c` against the real `textfile.c`:

- a written file reads back byte for byte
- a missing file returns `-1` and leaves the buffer untouched
- reading into a 5-byte buffer truncates to 4 bytes and terminates
- an empty file reads as 0 bytes and an empty string
- lines are split and trimmed, blank lines included
- the line count respects `max`
- trim removes surrounding whitespace and leaves trimmed text alone
- a capacity of 0 is refused and the buffer is not touched
- a write that does not fit on the disk reports failure (the test limits the file size to imitate a full disk)

The truncation test is the important one: it proves the terminator stays inside the buffer for a file larger than it.

## Common mistakes

- **Forgetting `fclose`.** Leaks a descriptor and may lose buffered writes.
- **Using the result of `fopen` without checking.** A missing file is `NULL`, and `fread(NULL)` crashes.
- **Off-by-one in the terminator.** Reading `cap` bytes leaves no room for `'\0'`.
- **Calling `strlen` on an unterminated buffer.** It walks off the end.
- **Using text mode for binary data.** Windows changes the bytes.
- **Keeping line pointers after the buffer changes.** They point into it.
- **`memcpy` on overlapping regions.** Use `memmove`.
- **`isspace` on a signed char.** Cast to `unsigned char`.
- **Assuming a path is relative to the executable.** It is relative to the working directory.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The log lines appear, and `Up` and `Down` scroll them.
- Edit `assets/sample.log`, press `R`, and the change shows without a restart.
- Start the program from another folder and it shows an error line instead of crashing.
- `make test` finishes without an assertion message.

## Exercises

1. Show the file size and the truncation flag in the HUD.
2. Add horizontal scrolling for long lines.
3. Highlight the searched word with `strstr` and a search box.
4. Count `ERROR` and `WARN` lines with the hash map from `0x11`.
5. Write changes back to the log with `file_write` and reload.
6. Handle `\r\n` explicitly and test with a Windows-style file.
7. Add a tail mode that shows the last 17 lines instead of the first.
8. Replace the fixed buffer with an arena allocation from `0x0F` sized to the file.

## Answers

1. `file_read` returns the number of bytes. If it equals `cap - 1` the buffer is full, and the file may have been cut.
2. Skip the first `n` characters, but never more than `strlen(line)`, or you read past the end.
3. `strstr` returns a pointer to the match. Measure the text before it to find the x position, and draw a rectangle there first.
4. For every line, find the level word and raise its count in the map.
5. `text_lines` replaced the line ends with zeros, so write the lines one by one with `\n` between them, not the buffer.
6. If the last character of a line is `\r`, replace it with `\0`. Test with the text `"a\r\nb\r\n"`.
7. Start at `count - 17`, but not below 0.
8. Find the size with `fseek` and `ftell`, allocate size + 1 bytes for the final zero, and check for `NULL`.

## What you learned

- A file is bytes; text is an interpretation, and UTF-8 is the common one.
- C uses `FILE *` with `fopen`/`fread`/`fwrite`/`fclose`, in binary mode for exact bytes.
- Every buffer write needs a capacity and a terminator.
- Strings are char arrays ending in zero; `strlen`, `strchr`, `strncmp` and `isspace` are the basic tools.
- In-place parsing replaces delimiters with terminators and stores pointers into the buffer.
- `memmove` for overlap, casts for `isspace`, and relative paths from the working directory.

## Next

[Lesson 0x13 - Logging and Asserts](chapter-0x13-logging-and-asserts.md): saying
what went wrong, where, and stopping when the impossible happens.
