/**
 * @file scene.h
 * @brief Header for the deferred scene switcher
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#ifndef SCENE_H
#define SCENE_H

#include <stdbool.h>

/**
 * @brief The game's scenes
 */
typedef enum {
  SCENE_MENU,   // Title menu.
  SCENE_LEVEL1, // First level.
  SCENE_LEVEL2, // Second level.
  SCENE_COUNT,  // Number of scenes, not a scene.
} scene_id_t;

/**
 * @brief Active scene and the one requested for the next frame
 */
typedef struct {
  scene_id_t current; // Scene running now.
  int pending;        // Requested scene, SCENE_COUNT for none.
} scene_state_t;

/**
 * @brief Start on the menu with nothing pending
 *
 * @param s scene state
 * @return none
 */
void scene_init(scene_state_t *s);

/**
 * @brief Ask for a scene change at the next safe point
 *
 * @param s scene state
 * @param id scene, ignored when out of range
 * @return none
 */
void scene_request(scene_state_t *s, scene_id_t id);

/**
 * @brief Apply a pending change
 *
 * @param s scene state
 * @return true when the active scene changed
 */
bool scene_apply(scene_state_t *s);

/**
 * @brief Scene waiting to run
 *
 * @param s scene state
 * @return scene id, or SCENE_COUNT when nothing is pending
 */
int scene_pending(const scene_state_t *s);

/**
 * @brief Scene running now
 *
 * @param s scene state
 * @return scene id
 */
scene_id_t scene_current(const scene_state_t *s);

#endif // SCENE_H
