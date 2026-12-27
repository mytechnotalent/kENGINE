/**
 * @file screen.h
 * @brief Header for the screen stack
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

#ifndef SCREEN_HH
#define SCREEN_HH

#include <stdbool.h>

// Maximum depth of the screen stack.
#define SCREEN_MAX 8

/**
 * @brief Kinds of screen
 */
typedef enum {
  SCREEN_TITLE,    // Title screen.
  SCREEN_PLAY,     // Gameplay.
  SCREEN_PAUSE,    // Pause overlay.
  SCREEN_GAMEOVER, // Game over.
  SCREEN_COUNT,    // Number of kinds.
} screen_kind_t;

/**
 * @brief A stack of screens
 */
typedef struct {
  screen_kind_t stack[SCREEN_MAX]; // Screens.
  int depth;                       // Number of screens.
} screens_t;

/**
 * @brief Start with the title screen
 *
 * @param s screens
 * @return none
 */
void screen_init(screens_t *s);

/**
 * @brief Push a screen onto the stack
 *
 * @param s screens
 * @param k kind
 * @return true when pushed
 */
bool screen_push(screens_t *s, screen_kind_t k);

/**
 * @brief Pop the top screen
 *
 * @param s screens
 * @return true when popped
 */
bool screen_pop(screens_t *s);

/**
 * @brief Replace the top screen
 *
 * @param s screens
 * @param k kind
 * @return true when replaced
 */
bool screen_replace(screens_t *s, screen_kind_t k);

/**
 * @brief Drop every screen and go back to a single title screen
 *
 * @param s screens
 * @return none
 */
void screen_home(screens_t *s);

/**
 * @brief The screen under the top one
 *
 * @param s screens
 * @return kind, or SCREEN_COUNT when nothing is underneath
 */
screen_kind_t screen_below(const screens_t *s);

/**
 * @brief The top screen, or SCREEN_TITLE when empty
 *
 * @param s screens
 * @return kind
 */
screen_kind_t screen_top(const screens_t *s);

/**
 * @brief Whether a kind is on the stack
 *
 * @param s screens
 * @param k kind
 * @return true when present
 */
bool screen_has(const screens_t *s, screen_kind_t k);

#endif // SCREEN_HH
