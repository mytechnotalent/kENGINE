/**
 * @file game.c
 * @brief Collecting keys and opening the doors they fit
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

#include "game.h"
#include "locks.h"
#include "room.h"
#include "ticker.h"
#include "raylib.h"
#include "raymath.h"

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Player speed in pixels per second.
#define SPEED 200.0f
// Doors and keys in the demo.
#define DOORS 3
#define KEY_N 3
// Left edge of each gate column.
static const float GATES[DOORS] = {160.0f, 330.0f, 520.0f};

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief A door with a place in the world
 */
typedef struct {
  door_t door;   // Lock state.
  Rectangle box; // Where it stands.
} door_ent_t;

/**
 * @brief A key lying in the world
 */
typedef struct {
  Vector2 pos;     // Position.
  key_kind_t kind; // Color.
  bool taken;      // Picked up.
} key_ent_t;

// The player and what it carries.
static Vector2 at;
static keys_t held;
// World items.
static door_ent_t doors[DOORS];
static key_ent_t items[KEY_N];

/**
 * @brief Place the doors
 *
 * @param none
 * @return none
 */
static void place_doors(void) {
  doors[0] = (door_ent_t){{KEY_NONE, false}, room_door(GATES[0])};
  doors[1] = (door_ent_t){{KEY_RED, false}, room_door(GATES[1])};
  doors[2] = (door_ent_t){{KEY_BLUE, false}, room_door(GATES[2])};
}

/**
 * @brief Place the keys
 *
 * @param none
 * @return none
 */
static void place_keys(void) {
  items[0] = (key_ent_t){{120, 80}, KEY_RED, false};
  items[1] = (key_ent_t){{300, 360}, KEY_BLUE, false};
  items[2] = (key_ent_t){{620, 80}, KEY_YELLOW, false};
}

/**
 * @brief Place the player, doors and keys
 *
 * @param none
 * @return none
 */
static void reset(void) {
  at = (Vector2){60, 220};
  keys_init(&held);
  place_doors();
  place_keys();
}

/**
 * @brief Whether a wall or a closed door blocks a point
 *
 * @param p position
 * @return true when blocked
 */
static bool blocked(Vector2 p) {
  bool solid = room_wall(GATES, DOORS, p);
  for (int i = 0; i < DOORS; ++i)
    solid = solid ||
            (!doors[i].door.open && CheckCollisionPointRec(p, doors[i].box));
  return solid;
}

/**
 * @brief Try the closed door under a point
 *
 * @param p point
 * @return none
 */
static void try_door_at(Vector2 p) {
  for (int i = 0; i < DOORS; ++i)
    if (CheckCollisionPointRec(p, doors[i].box))
      door_try(&doors[i].door, &held);
}

/**
 * @brief Compute the next position
 *
 * @param d direction
 * @param dt seconds
 * @return next position
 */
static Vector2 next_pos(Vector2 d, float dt) {
  return Vector2Add(at, Vector2Scale(d, SPEED * dt));
}

/**
 * @brief Read the direction keys
 *
 * @param none
 * @return direction
 */
static Vector2 read_dir(void) {
  return (Vector2){(float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)),
                   (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W))};
}

/**
 * @brief Move the player, bumping into doors
 *
 * @param dt seconds
 * @return none
 */
static void move_player(float dt) {
  Vector2 next = next_pos(read_dir(), dt);
  if (blocked(next))
    try_door_at(next);
  else
    at = next;
}

/**
 * @brief Pick up keys the player stands on
 *
 * @param none
 * @return none
 */
static void collect(void) {
  for (int i = 0; i < KEY_N; ++i)
    if (!items[i].taken && Vector2Distance(items[i].pos, at) < 12.0f) {
      keys_add(&held, items[i].kind);
      items[i].taken = true;
    }
}

/**
 * @brief Restart the room on R
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_R))
    reset();
}

/**
 * @brief Move and collect for one step
 *
 * @param none
 * @return none
 */
static void tick(void) {
  move_player(TICK_DT);
  collect();
}

/**
 * @brief Run the fixed steps this frame owes
 *
 * @param none
 * @return none
 */
static void update(void) {
  read_keys();
  int steps = ticker_update(&ticker, GetFrameTime(), MAX_TICKS);
  for (int i = 0; i < steps; ++i)
    tick();
}

/**
 * @brief Color of a key kind
 *
 * @param kind key kind
 * @return color, gray when no key is needed
 */
static Color key_color(key_kind_t kind) {
  static const Color colors[KEY_KINDS] = {GRAY, RED, BLUE, GOLD};
  return colors[kind];
}

/**
 * @brief Draw one door
 *
 * @param i door index
 * @return none
 */
static void draw_door(int i) {
  door_t d = doors[i].door;
  Rectangle r = doors[i].box;
  Color c = d.open ? GREEN : key_color(d.need);
  DrawRectangleRec(r, d.open ? Fade(GREEN, 0.3f) : Fade(c, 0.5f));
  DrawRectangleLinesEx(r, 2.0f, c);
}

/**
 * @brief Draw the wall above and below one doorway
 *
 * @param x left edge of the gate column
 * @return none
 */
static void draw_gate(float x) {
  int below = GATE_TOP + GATE_H;
  DrawRectangle((int)x, ROOM_TOP, GATE_W, GATE_TOP - ROOM_TOP, DARKGRAY);
  DrawRectangle((int)x, below, GATE_W, ROOM_TOP + ROOM_HEIGHT - below,
                DARKGRAY);
}

/**
 * @brief Draw the room, the gates and their doors
 *
 * @param none
 * @return none
 */
static void draw_doors(void) {
  DrawRectangleLines(ROOM_LEFT, ROOM_TOP, ROOM_WIDTH, ROOM_HEIGHT, DARKGRAY);
  for (int i = 0; i < DOORS; ++i) {
    draw_gate(GATES[i]);
    draw_door(i);
  }
}

/**
 * @brief Draw the keys still lying around
 *
 * @param none
 * @return none
 */
static void draw_keys(void) {
  for (int i = 0; i < KEY_N; ++i)
    if (!items[i].taken)
      DrawRectangle((int)items[i].pos.x - 5, (int)items[i].pos.y - 5, 10, 10,
                    key_color(items[i].kind));
}

/**
 * @brief Draw the held keys and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText("held:", 10, 10, 16, DARKGRAY);
  for (key_kind_t k = KEY_RED; k < KEY_KINDS; ++k)
    if (keys_has(&held, k))
      DrawRectangle(60 + k * 20, 12, 12, 12, key_color(k));
  DrawText("WASD into doors   R: reset   Esc quit", 10, 30, 16, GRAY);
}

/**
 * @brief Draw the doors, keys and player
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  draw_doors();
  draw_keys();
  DrawRectangle((int)at.x - 8, (int)at.y - 8, 16, 16, ORANGE);
  draw_hud();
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
  draw_scene();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x8C: Keys");
  reset();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
