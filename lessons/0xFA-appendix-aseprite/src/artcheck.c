/**
 * @file artcheck.c
 * @brief Checks an exported sheet against its data and the palette
 * @author Kevin Thomas
 * @date December 26, 2026
 *
 *
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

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
