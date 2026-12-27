/**
 * @file locks_test.c
 * @brief Tests for keys and locked doors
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

#include "locks.h"
#include "room.h"
#include <assert.h>

// The gates of the demo.
static const float GATES[] = {160.0f, 330.0f, 520.0f};

/**
 * @brief A new inventory carries nothing
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  keys_t k;
  keys_init(&k);
  assert(k.keys == 0 && !keys_has(&k, KEY_RED));
}

/**
 * @brief A key is carried once
 *
 * @param none
 * @return none
 */
static void test_add(void) {
  keys_t k;
  keys_init(&k);
  assert(keys_add(&k, KEY_RED));
  assert(!keys_add(&k, KEY_RED));
  assert(keys_has(&k, KEY_RED));
}

/**
 * @brief Keys are independent bits
 *
 * @param none
 * @return none
 */
static void test_independent(void) {
  keys_t k;
  keys_init(&k);
  keys_add(&k, KEY_RED);
  assert(keys_has(&k, KEY_RED) && !keys_has(&k, KEY_BLUE));
  keys_add(&k, KEY_BLUE);
  assert(keys_has(&k, KEY_RED) && keys_has(&k, KEY_BLUE));
}

/**
 * @brief None and invalid kinds are refused and never held
 *
 * @param none
 * @return none
 */
static void test_guards(void) {
  keys_t k;
  keys_init(&k);
  assert(!keys_add(&k, KEY_NONE) && !keys_add(&k, KEY_KINDS));
  assert(!keys_has(&k, KEY_NONE) && !keys_has(&k, KEY_KINDS));
}

/**
 * @brief An unlocked door opens once
 *
 * @param none
 * @return none
 */
static void test_unlocked(void) {
  keys_t k;
  door_t d = {KEY_NONE, false};
  keys_init(&k);
  assert(door_try(&d, &k));
  assert(d.open && !door_try(&d, &k));
}

/**
 * @brief A locked door refuses without its key and opens with it
 *
 * @param none
 * @return none
 */
static void test_locked(void) {
  keys_t k;
  door_t d = {KEY_BLUE, false};
  keys_init(&k);
  keys_add(&k, KEY_RED);
  assert(!door_try(&d, &k) && !d.open);
}

/**
 * @brief The door opens once the matching key is added
 *
 * @param none
 * @return none
 */
static void test_locked_opens(void) {
  keys_t k;
  door_t d = {KEY_BLUE, false};
  keys_init(&k);
  keys_add(&k, KEY_RED);
  keys_add(&k, KEY_BLUE);
  assert(door_try(&d, &k) && d.open);
}

/**
 * @brief The key stays held after opening a door
 *
 * @param none
 * @return none
 */
static void test_kept(void) {
  keys_t k;
  door_t a = {KEY_RED, false}, b = {KEY_RED, false};
  keys_init(&k);
  keys_add(&k, KEY_RED);
  assert(door_try(&a, &k) && door_try(&b, &k));
}

/**
 * @brief A gate column is solid everywhere except its doorway
 *
 * @param none
 * @return none
 */
static void test_gate_closed(void) {
  for (int y = ROOM_TOP; y < ROOM_TOP + ROOM_HEIGHT; ++y) {
    bool doorway = y >= GATE_TOP && y < GATE_TOP + GATE_H;
    assert(room_wall(GATES, 3, (Vector2){165.0f, (float)y}) == !doorway);
  }
}

/**
 * @brief The room keeps the player in
 *
 * @param none
 * @return none
 */
static void test_room_edge(void) {
  assert(room_wall(GATES, 3, (Vector2){10.0f, 200.0f}));
  assert(room_wall(GATES, 3, (Vector2){100.0f, 440.0f}));
  assert(!room_wall(GATES, 3, (Vector2){60.0f, 220.0f}));
}

int main(void) {
  test_init(), test_add();
  test_independent(), test_guards();
  test_unlocked(), test_locked(), test_locked_opens();
  test_kept(), test_gate_closed(), test_room_edge();
  return 0;
}
