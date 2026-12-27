/**
 * @file hud.h
 * @brief Header for the HUD and status bar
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

#include "raylib.h"

// Status bar size and the padding inside its frame, in pixels.
#define HUD_W 240
#define HUD_HH 68
#define HUD_PAD 4
// Health and armor value that fills a bar.
#define HUD_FULL 100.0f

/**
 * @brief Player status for the HUD
 */
typedef struct {
  float hp;     // Health.
  float armor;  // Armor.
  int ammo;     // Shells.
  int ammo_max; // Shell cap.
} status_t;

/**
 * @brief A crosshair
 */
typedef struct {
  float size;  // Arm length.
  float gap;   // Gap from center.
  float thick; // Line thickness.
} crosshair_t;

/**
 * @brief Width of a bar for a value, always inside the frame
 *
 * @param value current value
 * @param full value that fills the bar
 * @return width in pixels, 0 to HUD_W minus the padding
 */
int hud_bar_width(float value, float full);

/**
 * @brief Draw the status bar
 *
 * @param s status
 * @param x left
 * @param y top
 * @return none
 */
void hud_status(const status_t *s, int x, int y);

/**
 * @brief Draw a crosshair
 *
 * @param c crosshair
 * @param cx center x
 * @param cy center y
 * @return none
 */
void hud_crosshair(const crosshair_t *c, int cx, int cy);

/**
 * @brief Brightness of the world for a health value
 *
 * @param hp health
 * @return 1 when healthy, 0.7 at 50 or below, 0.4 at 25 or below
 */
float hud_health_tint(float hp);

/**
 * @brief Multiply a color by a brightness
 *
 * @param c color
 * @param k brightness, 0 to 1
 * @return darker color with the same alpha
 */
Color hud_shade(Color c, float k);

#endif // HUD_H
