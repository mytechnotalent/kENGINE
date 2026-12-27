/**
 * @file game.c
 * @brief A first-person view drawn room by room through doorways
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
#include "portals.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>
#include <stddef.h>

// Tangent of half the 60 degree field of view.
#define TAN_HALF 0.577350f
// Player speed, turn speed and distance kept from walls.
#define SPEED 3.0f
#define TURN 2.0f
#define RADIUS 0.2f
// Pixels per map unit on the floor plan, and its corner.
#define PLAN 14.0f
#define PLAN_X 10.0f
#define PLAN_Y 34.0f

// Rooms on the floor plan, in map units.
static const Rectangle ROOMS[] = {
    {0, 0, 4, 4}, {4, 0, 4, 4}, {8, 0, 4, 4}, {4, 4, 4, 3}};
// Number of rooms.
#define COUNT (int)(sizeof(ROOMS) / sizeof(ROOMS[0]))
// Wall color of each room.
static const Color PAINT[COUNT] = {BEIGE, SKYBLUE, PINK, LIME};
// Whole picture, from the left to the right border.
static const range_t WHOLE = {-TAN_HALF, TAN_HALF};

// The portal graph.
static portal_graph_t graph;
// The player.
static view_t view = {{1.5f, 3.2f}, {1.0f, 0.0f}};

/**
 * @brief Link the rooms through doorways
 *
 * @param none
 * @return none
 */
static void build(void) {
  portals_init(&graph);
  portals_door(&graph, (portal_t){0, 1, {4, 1.5f}, {4, 2.5f}});
  portals_door(&graph, (portal_t){1, 2, {8, 2.5f}, {8, 3.5f}});
}

/**
 * @brief Room containing a point
 *
 * @param p map position
 * @return room index, or -1 outside
 */
static int room_at(Vector2 p) {
  for (int i = 0; i < COUNT; ++i)
    if (CheckCollisionPointRec(p, ROOMS[i]))
      return i;
  return -1;
}

/**
 * @brief Floor of a doorway, without the space next to its posts
 *
 * @param d doorway, p above q on the plan
 * @return area on the map
 */
static Rectangle door_area(const portal_t *d) {
  return (Rectangle){d->p.x - RADIUS, d->p.y + RADIUS, 2 * RADIUS,
                     d->q.y - d->p.y - 2 * RADIUS};
}

/**
 * @brief Whether a point is inside a doorway, away from its posts
 *
 * @param p map position
 * @return true in a doorway
 */
static bool in_door(Vector2 p) {
  for (int i = 0; i < graph.count; ++i)
    if (CheckCollisionPointRec(p, door_area(&graph.list[i])))
      return true;
  return false;
}

/**
 * @brief Floor of a room, without the space next to its walls
 *
 * @param r room
 * @return area on the map
 */
static Rectangle room_area(Rectangle r) {
  return (Rectangle){r.x + RADIUS, r.y + RADIUS, r.width - 2 * RADIUS,
                     r.height - 2 * RADIUS};
}

/**
 * @brief Whether the player fits at a point
 *
 * @param p map position
 * @return true away from walls or in a doorway
 */
static bool is_free(Vector2 p) {
  for (int i = 0; i < COUNT; ++i)
    if (CheckCollisionPointRec(p, room_area(ROOMS[i])))
      return true;
  return in_door(p);
}

/**
 * @brief Move by a step if the player fits there
 *
 * @param step map movement
 * @return none
 */
static void try_move(Vector2 step) {
  Vector2 to = Vector2Add(view.eye, step);
  if (is_free(to))
    view.eye = to;
}

/**
 * @brief Walk with WASD, one axis at a time
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void walk(float dt) {
  float m = (float)(IsKeyDown(KEY_W) - IsKeyDown(KEY_S)) * SPEED * dt;
  float s = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)) * SPEED * dt;
  Vector2 f = view.forward;
  try_move((Vector2){f.x * m - f.y * s, 0.0f});
  try_move((Vector2){0.0f, f.y * m + f.x * s});
}

/**
 * @brief Put the player in the middle of the next room
 *
 * @param none
 * @return none
 */
static void next_room(void) {
  Rectangle r = ROOMS[(room_at(view.eye) + 1) % COUNT];
  view.eye = (Vector2){r.x + r.width / 2, r.y + r.height / 2};
}

/**
 * @brief Read the keys and move the player
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = fminf(GetFrameTime(), 0.05f);
  float a = (float)(IsKeyDown(KEY_RIGHT) - IsKeyDown(KEY_LEFT)) * TURN * dt;
  view.forward = Vector2Normalize(Vector2Rotate(view.forward, a));
  walk(dt);
  if (IsKeyPressed(KEY_TAB))
    next_room();
}

/**
 * @brief Distance at which a ray leaves a room
 *
 * @param r room
 * @param d ray direction
 * @param side set to true for a wall along x
 * @return distance in lengths of d
 */
static float wall_ahead(Rectangle r, Vector2 d, bool *side) {
  float x = d.x > 0 ? r.x + r.width : r.x, y = d.y > 0 ? r.y + r.height : r.y;
  float tx = fabsf(d.x) < 1e-6f ? INFINITY : (x - view.eye.x) / d.x;
  float ty = fabsf(d.y) < 1e-6f ? INFINITY : (y - view.eye.y) / d.y;
  *side = ty < tx;
  return fmaxf(fminf(tx, ty), 0.01f);
}

/**
 * @brief Wall color, darker far away and on walls along x
 *
 * @param room room index
 * @param t distance
 * @param side true for a wall along x
 * @return opaque color
 */
static Color shade(int room, float t, bool side) {
  float light = (side ? 0.7f : 1.0f) / (1.0f + t * 0.1f);
  return ColorLerp(BLACK, PAINT[room], light);
}

/**
 * @brief Draw the wall of one room in one screen column
 *
 * @param room room index
 * @param x screen column
 * @return none
 */
static void draw_strip(int room, int x) {
  float cam = (2.0f * ((float)x + 0.5f) / SCREEN_W - 1.0f) * TAN_HALF;
  Vector2 f = view.forward, d = {f.x - f.y * cam, f.y + f.x * cam};
  bool side;
  float t = wall_ahead(ROOMS[room], d, &side);
  float h = SCREEN_W / (2.0f * TAN_HALF) / t;
  DrawRectangle(x, (int)((SCREEN_H - h) / 2), 1, (int)h, shade(room, t, side));
}

/**
 * @brief First screen column whose center is right of a sideways offset
 *
 * @param cam offset at distance 1
 * @return column
 */
static int column(float cam) {
  return (int)ceilf((cam / TAN_HALF + 1.0f) * SCREEN_W / 2.0f - 0.5f);
}

/**
 * @brief Draw the part of a room that shows through the doorways before it
 *
 * @param room room index
 * @param r visible range
 * @param user not used
 * @return none
 */
static void draw_room(int room, range_t r, void *user) {
  (void)user;
  for (int x = column(r.lo); x < column(r.hi); ++x)
    draw_strip(room, x);
}

/**
 * @brief Draw the view of the player
 *
 * @param none
 * @return bitmask of the visible rooms
 */
static unsigned draw_view(void) {
  DrawRectangle(0, 0, SCREEN_W, SCREEN_H / 2, DARKGRAY);
  DrawRectangle(0, SCREEN_H / 2, SCREEN_W, SCREEN_H / 2, BROWN);
  return portals_see(&graph, room_at(view.eye), view, WHOLE, draw_room, NULL);
}

/**
 * @brief Map position on the floor plan
 *
 * @param p map position
 * @return screen position
 */
static Vector2 on_plan(Vector2 p) {
  return (Vector2){PLAN_X + p.x * PLAN, PLAN_Y + p.y * PLAN};
}

/**
 * @brief Draw one room on the plan: bright when seen, gray when only reachable
 *
 * @param i room index
 * @param seen visible rooms
 * @param reach reachable rooms
 * @return none
 */
static void plan_room(int i, unsigned seen, unsigned reach) {
  Vector2 p = on_plan((Vector2){ROOMS[i].x, ROOMS[i].y});
  Rectangle r = {p.x, p.y, ROOMS[i].width * PLAN, ROOMS[i].height * PLAN};
  Color dark = (reach >> i) & 1u ? GRAY : BLACK;
  DrawRectangleRec(r, (seen >> i) & 1u ? PAINT[i] : dark);
  DrawRectangleLinesEx(r, 1.0f, DARKBLUE);
}

/**
 * @brief Draw a line from the player to one border of the picture
 *
 * @param cam sideways offset at distance 1
 * @return none
 */
static void plan_ray(float cam) {
  Vector2 f = view.forward, d = {f.x - f.y * cam, f.y + f.x * cam};
  Vector2 end = Vector2Add(view.eye, Vector2Scale(d, 2.0f));
  DrawLineV(on_plan(view.eye), on_plan(end), MAROON);
}

/**
 * @brief Draw the rooms, the doorways and the player from above
 *
 * @param seen visible rooms
 * @return none
 */
static void draw_plan(unsigned seen) {
  unsigned reach = portals_reach(&graph, room_at(view.eye));
  for (int i = 0; i < COUNT; ++i)
    plan_room(i, seen, reach);
  for (int i = 0; i < graph.count; ++i)
    DrawLineEx(on_plan(graph.list[i].p), on_plan(graph.list[i].q), 3, GOLD);
  plan_ray(-TAN_HALF), plan_ray(TAN_HALF);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  draw_plan(draw_view());
  DrawText("WASD walk   arrows turn   Tab next room   Esc quit", 10, 10, 16,
           RAYWHITE);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x5C: Portals");
  build();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
