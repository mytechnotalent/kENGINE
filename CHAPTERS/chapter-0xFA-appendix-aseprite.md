# Lesson 0xFA - Appendix: Aseprite

> **Before you start:** [Lesson 0xF9 - Appendix: raylib](chapter-0xF9-appendix-raylib.md)
>
> **Goal:** look up every Aseprite command and every script function this book uses, and draw, export and check a small animated coin with them. By the end you will be able to make a sprite sheet with one command and prove that it is right before the game ever loads it.
>
> **Files:** [`lessons/0xFA-appendix-aseprite/`](../lessons/0xFA-appendix-aseprite/)

This is a reference chapter. It adds nothing to the game. Its program is called `artcheck`.

## What you need

- Lesson `0xA0`: the palette of 64 colors
- Lesson `0xA2`: the first enemy sheet made by a script
- Lesson `0x75`: reading the JSON file of an export
- Aseprite 1.3 only if you want to draw the coin again; the checker works without it

## New words

| Word | Meaning |
| --- | --- |
| command line | a program started by typing its name and options, without clicking |
| batch mode | running without a window, for scripts |
| Lua | a small programming language that many programs use for their scripts |
| indexed picture | a picture whose pixels are palette numbers, not colors |
| cel | the picture of one layer in one frame |
| sheet | one picture file with all frames side by side |
| visible pixel | a pixel that is not see-through |

## How the art of this book is made

All pictures of the game are drawn by scripts, not by hand. A script is a text file with commands such as "fill an oval here". Aseprite runs the script and saves a file that you can open, change and save like any other drawing. Two commands lead from a script to the game:

```sh
aseprite -b --script assets/coin.lua
aseprite -b assets/coin.aseprite --sheet assets/coin.png \
  --sheet-columns 4 --data assets/coin.json --format json-array --list-tags
```

The first makes `coin.aseprite`, the work file. The second reads it and writes two files for the game: a picture with all frames and a description in JSON.

On macOS the program sits inside the app: `/Applications/Aseprite.app/Contents/MacOS/aseprite`. The `Makefile` knows this place. If yours is elsewhere, type `make art ASEPRITE=/your/path`.

## The command line

These options appear in the book:

| Option | What it does |
| --- | --- |
| `-b` | batch mode: no window |
| `--script FILE` | run a Lua script |
| `--sheet FILE.png` | put all frames into one picture |
| `--sheet-columns N` | start a new row after N frames |
| `--data FILE.json` | write a description of the sheet |
| `--format json-array` | list the frames in order; the other choice, `json-hash`, uses their names as keys |
| `--list-tags` | put the tags into the description |
| `--version` | print the version |

The order matters. An option such as `--sheet` works on the files named before it. If you forget `--list-tags`, the export works but the description has no tags, and the game finds no animation.

## The Lua functions

Lua looks a little like C without types. `local` makes a variable, `..` joins texts, and a colon calls a function of an object: `s:saveAs("x")`. Lists start at 1, not at 0.

| You write | What it does |
| --- | --- |
| `Sprite(32, 32, ColorMode.INDEXED)` | a new drawing, its pixels are palette numbers |
| `Palette{ fromFile = "assets/kengine.gpl" }` | read a palette file |
| `s:setPalette(p)` | use this palette |
| `s.transparentColor = 0` | number 0 is see-through |
| `s:newEmptyFrame()` | add a frame at the end |
| `s:newCel(s.layers[1], 2)` | a place for a picture: first layer, frame 2 |
| `Image(32, 32, ColorMode.INDEXED)` | an empty picture for a cel, set with `cel.image = ...` |
| `img:drawPixel(x, y, c)` | set one pixel to palette number `c` |
| `img.width`, `img.height` | size of the picture |
| `s.frames[2].duration = 0.12` | show frame 2 for 0.12 seconds |
| `s:newTag(1, 4).name = "spin"` | frames 1 to 4 are the animation "spin" |
| `s:saveAs("a.aseprite")` | save the work file |
| `s:saveCopyAs("a.png")` | save a copy in another format |
| `dofile("assets/pix.lua")` | run another script and use what it returns |

Aseprite can do much more. These functions were enough for all the art of the game.

Our own helpers are in `assets/pix.lua`:

| Helper | What it does |
| --- | --- |
| `pix.rgb(r, g, b)` | palette number of a color, each part from 0 to 3 |
| `pix.sprite(w, h)` | a new drawing with our palette |
| `pix.frame(s, n)` | the picture of frame n, made when needed |
| `pix.dot`, `pix.rect`, `pix.oval`, `pix.poly` | one pixel, a filled box, a filled oval, a filled shape with straight sides |
| `pix.inside` | whether a point lies in such a shape |
| `pix.speckle` | small dots at places that look random but are the same every time |

## The 64 colors

Every picture uses the same palette. Slot 0 is see-through. The other slots are a cube: red, green and blue each have four steps, 0, 85, 170 and 255.

```text
number = r * 16 + g * 4 + b        r, g and b from 0 to 3
```

The gold of the coin is `rgb(3, 2, 0)`: 3 x 16 + 2 x 4 + 0 = 56. Its real color is red 255, green 170, blue 0. Black would be number 0, but that one is see-through, so black has slot 1. The dark blue that belongs there, `rgb(0, 0, 1)`, is the one color the book gives up.

Why so few colors? Pictures made at different times still fit together, and one table can change all of them, for a red flash or for darkness.

## The coin

This is the whole script:

```lua
-- Lesson 0xFA: a coin that turns, 4 frames of 32x32 with the tag spin.

local pix = dofile("assets/pix.lua")
local rgb = pix.rgb
local GOLD, LIGHT, DARK = rgb(3, 2, 0), rgb(3, 3, 1), rgb(2, 1, 0)
local s = pix.sprite(32, 32)

-- Half widths of the coin: wide, narrower, seen from the side, narrower.
for i, rx in ipairs({12, 8, 3, 8}) do
  local img = pix.frame(s, i)
  pix.oval(img, 16, 16, rx, 12, DARK)
  pix.oval(img, 16, 16, rx - 1, 11, GOLD)
  pix.rect(img, 15, 10, 2, 12, LIGHT)
  s.frames[i].duration = 0.12
end

s:newTag(1, 4).name = "spin"
s:saveAs("assets/coin.aseprite")
```

A round coin that turns looks wide, then narrow, then you see only its edge, then it gets wider again. So the four frames use the half widths 12, 8, 3 and 8. Each frame is three shapes on top of each other: a dark oval, a gold one that is one pixel smaller, and a light bar.

## What the export says

A part of the real `coin.json`:

```text
   {
    "filename": "coin 1.aseprite",
    "frame": { "x": 32, "y": 0, "w": 32, "h": 32 },
    ...
    "duration": 120
   },
...
  "size": { "w": 128, "h": 32 },
  "frameTags": [
   { "name": "spin", "from": 0, "to": 3, "direction": "forward", "color": "#000000ff" }
  ]
```

Three things to notice. The script said 0.12 seconds, the file says 120 milliseconds. The script counted frames 1 to 4, the file counts 0 to 3. And frame 1 starts at x = 1 x 32 = 32, because all frames stand in one row.

## The code

```c
// src/artcheck.h
#ifndef ARTCHECK_H
#define ARTCHECK_H

#include "aseprite.h"
#include "palette.h"
#include "raylib.h"
#include <stdbool.h>

/**
 * @brief What was found in one sheet
 */
typedef struct {
  bool fits;             // The frames lie inside a picture of the right size.
  int visible;           // Pixels that are not see-through.
  int foreign;           // Visible pixels with a color outside the palette.
  int empty;             // Frames without a visible pixel.
  int used[PALETTE_MAX]; // Pixels per palette entry.
} art_t;

/**
 * @brief Compare a sheet with its description and the palette
 *
 * @param a receives the findings
 * @param s description from the JSON file
 * @param img picture
 * @param p palette
 * @return true when nothing is wrong
 */
bool art_check(art_t *a, const ase_sheet_t *s, const Image *img,
               const palette_t *p);

/**
 * @brief Number of different colors in a sheet
 *
 * @param a findings
 * @return palette entries with at least one pixel
 */
int art_colors(const art_t *a);

/**
 * @brief Load NAME.json and NAME.png, check them and print the result
 *
 * @param name path without its ending, such as assets/coin
 * @return true when nothing is wrong
 */
bool art_file(const char *name);

#endif // ARTCHECK_H
```

```c
// src/artcheck.c
#include "artcheck.h"
#include <stdio.h>
#include <string.h>

/**
 * @brief Whether a frame lies inside the picture
 *
 * @param f frame
 * @param img picture
 * @return true when no part of it sticks out
 */
static bool inside(const ase_frame_t *f, const Image *img) {
  Rectangle r = f->rect;
  return r.width > 0 && r.height > 0 && r.x + r.width <= (float)img->width &&
         r.y + r.height <= (float)img->height;
}

/**
 * @brief Whether the picture has the size and room its description promises
 *
 * @param s description
 * @param img picture
 * @return true when everything fits
 */
static bool all_fit(const ase_sheet_t *s, const Image *img) {
  bool ok = s->width == img->width && s->height == img->height;
  for (int i = 0; i < s->count; ++i)
    ok = ok && inside(&s->frames[i], img);
  return ok;
}

/**
 * @brief Count one pixel
 *
 * @param a findings
 * @param c color
 * @param p palette
 * @return none
 */
static void count_pixel(art_t *a, Color c, const palette_t *p) {
  int entry = c.a > 0 ? palette_find(p, c) : PALETTE_CLEAR;
  a->visible += c.a > 0;
  a->foreign += entry < 0;
  if (entry > PALETTE_CLEAR)
    ++a->used[entry];
}

/**
 * @brief Count every pixel of a frame
 *
 * @param a findings
 * @param img picture
 * @param r rectangle of the frame
 * @param p palette
 * @return none
 */
static void count_frame(art_t *a, const Image *img, Rectangle r,
                        const palette_t *p) {
  int before = a->visible, x0 = (int)r.x, y0 = (int)r.y, w = (int)r.width;
  for (int i = 0; i < w * (int)r.height; ++i)
    count_pixel(a, GetImageColor(*img, x0 + i % w, y0 + i / w), p);
  a->empty += a->visible == before;
}

bool art_check(art_t *a, const ase_sheet_t *s, const Image *img,
               const palette_t *p) {
  memset(a, 0, sizeof(*a));
  a->fits = all_fit(s, img);
  for (int i = 0; a->fits && i < s->count; ++i)
    count_frame(a, img, s->frames[i].rect, p);
  return a->fits && a->foreign == 0 && a->empty == 0;
}

int art_colors(const art_t *a) {
  int n = 0;
  for (int i = 0; i < PALETTE_MAX; ++i)
    n += a->used[i] > 0;
  return n;
}

/**
 * @brief Print one tag
 *
 * @param s description
 * @param t tag
 * @return none
 */
static void print_tag(const ase_sheet_t *s, const ase_tag_t *t) {
  float ms = s->frames[t->from].duration * 1000.0f;
  printf("  tag %-8s frames %d to %d, %.0f ms each\n", t->name, t->from, t->to,
         (double)ms);
}

/**
 * @brief Print the frames and tags of a description
 *
 * @param s description
 * @return none
 */
static void print_sheet(const ase_sheet_t *s) {
  Rectangle r = s->frames[0].rect;
  printf("  %d x %d pixels, %d frames of %.0f x %.0f\n", s->width, s->height,
         s->count, (double)r.width, (double)r.height);
  for (int i = 0; i < s->tag_count; ++i)
    print_tag(s, &s->tags[i]);
}

/**
 * @brief Print the findings
 *
 * @param a findings
 * @param ok whether nothing is wrong
 * @return ok
 */
static bool print_art(const art_t *a, bool ok) {
  if (!a->fits)
    return printf("  the picture does not fit its description\n"), false;
  printf("  %d visible pixels, %d colors, %d outside the palette\n", a->visible,
         art_colors(a), a->foreign);
  printf("  %d empty frames\n  %s\n", a->empty, ok ? "ok" : "NOT OK");
  return ok;
}

/**
 * @brief Check a loaded sheet and print everything
 *
 * @param s description
 * @param img picture
 * @return true when nothing is wrong
 */
static bool show(const ase_sheet_t *s, const Image *img) {
  palette_t p;
  art_t a;
  palette_init(&p), print_sheet(s);
  bool ok = art_check(&a, s, img, &p);
  return print_art(&a, ok);
}

/**
 * @brief Load NAME.json
 *
 * @param s receives the description
 * @param name path without its ending
 * @return false when it is missing or holds no frames
 */
static bool load_sheet(ase_sheet_t *s, const char *name) {
  char *json = LoadFileText(TextFormat("%s.json", name));
  bool ok = json != NULL && ase_load(s, json);
  return UnloadFileText(json), ok;
}

bool art_file(const char *name) {
  static ase_sheet_t sheet;
  Image img = LoadImage(TextFormat("%s.png", name));
  bool ok = load_sheet(&sheet, name) && img.data != NULL;
  printf("%s%s\n", name, ok ? "" : ": no .json or .png file");
  ok = ok && show(&sheet, &img);
  return UnloadImage(img), ok;
}
```

```c
// src/main.c
#include "artcheck.h"

int main(int argc, char **argv) {
  bool ok = argc > 1;
  SetTraceLogLevel(LOG_NONE);
  for (int i = 1; i < argc; ++i)
    ok = art_file(argv[i]) && ok;
  return ok ? 0 : 1;
}
```

These files are unchanged:

| File | What it does | Explained in |
| --- | --- | --- |
| `src/palette.h`, `src/palette.c` | the 64 colors, and writing them as a `.gpl` file | `0xA0` |
| `src/aseprite.h`, `src/aseprite.c` | reads the description of a sheet | `0x75` |
| `src/json.h`, `src/json.c` | reads JSON | `0x62` |
| `assets/pix.lua`, `assets/kengine.gpl` | drawing helpers and palette for Aseprite | `0xA0` to `0xA2` |

## Build and run

```sh
cd lessons/0xFA-appendix-aseprite
make run
```

It checks the coin:

```text
assets/coin
  128 x 32 pixels, 4 frames of 32 x 32
  tag spin     frames 0 to 3, 120 ms each
  1142 visible pixels, 3 colors, 0 outside the palette
  0 empty frames
  ok
```

Name other sheets without their endings to check them, too:

```text
./artcheck ../0xA2-enemy-sheet/assets/imp
../0xA2-enemy-sheet/assets/imp
  1024 x 512 pixels, 8 frames of 256 x 256
  tag idle     frames 0 to 3, 200 ms each
  tag walk     frames 4 to 7, 125 ms each
  141984 visible pixels, 6 colors, 0 outside the palette
  0 empty frames
  ok
```

`make art` draws and exports the coin again. It needs Aseprite.

## Line by line

### artcheck.c

- `inside` asks whether a frame lies in the picture. The last frame of the coin starts at x = 96 and is 32 wide: 96 + 32 = 128, and the picture is 128 wide, so it fits exactly.
- `all_fit` compares the size in the description with the size of the picture, then asks `inside` for every frame.
- `count_pixel` looks at one color. See-through pixels do not count. The others are searched in the palette: gold gives 56, and `used[56]` grows by one. A color that is not there gives -1, and `foreign` grows.
- `count_frame` visits every pixel of a frame with one counter. In a frame 32 wide, pixel 70 is in column 70 % 32 = 6 and row 70 / 32 = 2. If `visible` is the same as before, the frame was empty.
- `art_check` clears the findings and looks at the size first. When the picture does not fit its description, it reads no pixel at all.
- `art_colors` counts the palette entries that were used at least once.
- `print_tag` and `print_sheet` print the description, `print_art` the findings.
- `show` makes the palette and joins checking and printing.
- `load_sheet` reads the `.json` file. `art_file` loads both files, checks them, and gives the memory back in every case.

### main.c

- It checks every name on the command line. The exit code is 0 only when all sheets are fine, so a script can stop at a bad one.

## Under the hood

### Why look for almost-right colors?

Nobody sees the difference between red 255 and red 254. But the game changes colors by their number: a palette effect looks for exactly this gold and replaces it. One pixel with 254 stays as it was and glows in the wrong moment. Such pixels appear when a picture was scaled smoothly, saved as JPEG or drawn with a soft brush. A program finds them all in a blink.

### Work file and product

`coin.aseprite` is the work file. It has layers, frames and tags. `coin.png` and `coin.json` are products, made from it. Change the work file and export again; never paint in the product, because the next export writes over it. Here even the work file is a product, of `coin.lua`. If you paint in `coin.aseprite` by hand, do not run the script again.

## Testing

`make test` prints:

```text
assets/coin
  128 x 32 pixels, 4 frames of 32 x 32
  tag spin     frames 0 to 3, 120 ms each
  1142 visible pixels, 3 colors, 0 outside the palette
  0 empty frames
  ok
assets/nothing: no .json or .png file
artcheck: good, bad, palette file, files: ok
```

- **good:** a picture of 8 x 2 pixels with one gold pixel per frame. The numbers must be exact.
- **bad:** the same picture with one pixel of red 254, with one empty frame, and one pixel too narrow. Each time only that mistake is reported.
- **palette file:** `palette.c` writes its colors to a file, and it must be equal to `assets/kengine.gpl`, letter by letter. So the C program and Aseprite use the same colors.

Broken on purpose, both versions were caught: not counting foreign colors, and reading pixels although the picture does not fit.

We also looked at the exported coin with our own eyes. A program can say that the colors are allowed. It cannot say that the picture looks like a coin.

## Common mistakes

- **Running a script from another folder.** `assets/pix.lua` is searched from the folder in which you type the command. Start in the lesson folder.
- **Counting from 0 in Lua.** `s.frames[0]` does not exist. The first frame is 1.
- **Exporting with other colors.** A new drawing made by hand has the standard palette of Aseprite. Load `kengine.gpl` first.
- **Black that is not there.** Number 0 is see-through. Use `pix.rgb(0, 0, 0)`, which gives 1.

## Checkpoint

You are done when

- `make run` ends with `ok`,
- you can calculate the palette number of `rgb(2, 1, 0)`,
- you know which of the four coin files you would change to make the coin silver.

## Exercises

1. Which palette numbers do the three colors of the coin have?
2. A sheet has 8 frames of 256 x 256 in 4 columns. Where does frame 6 begin?
3. Make the coin silver, with `rgb(2, 2, 2)`, `rgb(3, 3, 3)` and `rgb(1, 1, 1)`, and export it.
4. Add a second tag "still" with only frame 1. What does `artcheck` print?

## Answers

1. Gold is 56. Light is `rgb(3, 3, 1)`: 48 + 12 + 1 = 61. Dark is `rgb(2, 1, 0)`: 32 + 4 = 36.
2. Column 6 % 4 = 2, row 6 / 4 = 1, so x = 512 and y = 256.
3. Change the three colors in `coin.lua` and type `make art`. The numbers are 42, 63 and 21. `make run` still reports 3 colors.
4. Write `s:newTag(1, 1).name = "still"` before `saveAs`. A second line appears: frames 0 to 0, 120 ms each.

## What you learned

- Two commands lead from a drawing script to a picture and its description.
- Lua counts frames from 1, the exported file from 0.
- One palette for all pictures can be checked by a program.
- Work files are changed, products are made again.

## Next

The maps come from the third tool: [0xFB - Appendix: Tiled](chapter-0xFB-appendix-tiled.md).
