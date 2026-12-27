/**
 * @file hud.c
 * @brief HUD layout: regions and icon places
 * @author Kevin Thomas
 * @date 2026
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#include "hud.h"

hud_rect_t hud_rect(int x, int y, int w, int ht) {
  return (hud_rect_t){x, y, w, ht};
}

void hud_layout_init(hud_layout_t *h, int screen_w, int screen_h) {
  h->health = hud_rect(50, screen_h - 74, 200, 12);
  h->armor = hud_rect(50, screen_h - 32, 200, 12);
  h->ammo = hud_rect(screen_w - 90, screen_h - 42, 80, 32);
  h->score = hud_rect(screen_w - 90, 10, 80, 32);
}

hud_rect_t hud_icon(const hud_rect_t *r) {
  int y = r->y + (r->h - HUD_ICON) / 2;
  return hud_rect(r->x - HUD_GAP - HUD_ICON, y, HUD_ICON, HUD_ICON);
}

bool hud_contains(const hud_rect_t *r, int x, int y) {
  return x >= r->x && x < r->x + r->w && y >= r->y && y < r->y + r->h;
}
