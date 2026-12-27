/**
 * @file hud.h
 * @brief Header for the HUD layout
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

#ifndef HUD_H
#define HUD_H

#include <stdbool.h>

// Icon size, and the distance from an icon to its region.
#define HUD_ICON 32
#define HUD_GAP 8

/**
 * @brief A rectangle on the screen, in whole pixels
 */
typedef struct {
  int x; // Left.
  int y; // Top.
  int w; // Width.
  int h; // Height.
} hud_rect_t;

/**
 * @brief Where everything goes; each region leaves room for an icon on its left
 */
typedef struct {
  hud_rect_t health; // Health bar.
  hud_rect_t armor;  // Armor bar.
  hud_rect_t ammo;   // Ammo counter.
  hud_rect_t score;  // Score counter.
} hud_layout_t;

/**
 * @brief Place the regions for a screen size
 *
 * @param h layout
 * @param screen_w screen width
 * @param screen_h screen height
 * @return none
 */
void hud_layout_init(hud_layout_t *h, int screen_w, int screen_h);

/**
 * @brief Make a rectangle
 *
 * @param x left
 * @param y top
 * @param w width
 * @param ht height
 * @return rectangle
 */
hud_rect_t hud_rect(int x, int y, int w, int ht);

/**
 * @brief Place of the icon that belongs to a region
 *
 * @param r region
 * @return 32x32 square to its left, on the same middle line
 */
hud_rect_t hud_icon(const hud_rect_t *r);

/**
 * @brief Whether a point is inside
 *
 * @param r rectangle
 * @param x point x
 * @param y point y
 * @return true from the left and top edge up to, not including, the right and
 * bottom edge
 */
bool hud_contains(const hud_rect_t *r, int x, int y);

#endif // HUD_H
