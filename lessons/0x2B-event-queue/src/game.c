/**
 * @file game.c
 * @brief Producers feeding a queue that handlers consume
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
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL the
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "game.h"
#include "eventq.h"
#include "raylib.h"
#include <stdio.h>

// Lines of history kept.
#define LINES 10
// Seconds between generated ticks.
#define TICK_EVERY 0.5f

// Events waiting to be handled.
static eventq_t queue;
// Recent event descriptions, used as a ring.
static char lines[LINES][48];
// Descriptions written so far.
static int written;
// Seconds since the last tick.
static float tick_timer;
// Number of ticks generated.
static int tick_no;
// Last click position.
static Vector2 last_click;

/**
 * @brief Append one description to the history ring
 *
 * @param s text
 * @return none
 */
static void add_line(const char *s) {
  snprintf(lines[written % LINES], sizeof(lines[0]), "%s", s);
  ++written;
}

/**
 * @brief Handle a key event
 *
 * @param e event
 * @return none
 */
static void on_key(const event_t *e) { add_line(TextFormat("key %d", e->a)); }

/**
 * @brief Handle a click event
 *
 * @param e event
 * @return none
 */
static void on_click(const event_t *e) {
  last_click = (Vector2){e->x, e->y};
  add_line(TextFormat("click %d,%d", (int)e->x, (int)e->y));
}

/**
 * @brief Handle a tick event
 *
 * @param e event
 * @return none
 */
static void on_tick(const event_t *e) { add_line(TextFormat("tick %d", e->a)); }

// One handler per event type, NULL where none is needed.
static const event_handler_t HANDLERS[EV_TYPES] = {
    [EV_KEY] = on_key,
    [EV_CLICK] = on_click,
    [EV_TICK] = on_tick,
};

/**
 * @brief Push typed characters as key events
 *
 * @param none
 * @return none
 */
static void produce_keys(void) {
  int c;
  while ((c = GetCharPressed()) > 0)
    eventq_push(&queue, (event_t){EV_KEY, c, 0, 0, 0});
}

/**
 * @brief Push a click event when the mouse is pressed
 *
 * @param none
 * @return none
 */
static void produce_click(void) {
  if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    return;
  Vector2 m = GetMousePosition();
  eventq_push(&queue, (event_t){EV_CLICK, 0, 0, m.x, m.y});
}

/**
 * @brief Push tick events on a timer
 *
 * @param none
 * @return none
 */
static void produce_ticks(void) {
  tick_timer += GetFrameTime();
  while (tick_timer >= TICK_EVERY)
    tick_timer -= TICK_EVERY,
        eventq_push(&queue, (event_t){EV_TICK, ++tick_no, 0, 0, 0});
}

/**
 * @brief Produce this frame's events and consume them all
 *
 * @param none
 * @return none
 */
static void update(void) {
  produce_keys();
  produce_click();
  produce_ticks();
  eventq_dispatch(&queue, HANDLERS);
}

/**
 * @brief Draw the recent event descriptions
 *
 * @param none
 * @return none
 */
static void draw_lines(void) {
  int shown = written < LINES ? written : LINES;
  for (int i = 0; i < shown; ++i)
    DrawText(lines[(written - shown + i) % LINES], 40, 140 + i * 22, 18,
             DARKGRAY);
}

/**
 * @brief Draw a cross at the last click
 *
 * @param none
 * @return none
 */
static void draw_marker(void) {
  DrawCircleLines((int)last_click.x, (int)last_click.y, 12.0f, MAROON);
  DrawLine((int)last_click.x - 14, (int)last_click.y, (int)last_click.x + 14,
           (int)last_click.y, MAROON);
  DrawLine((int)last_click.x, (int)last_click.y - 14, (int)last_click.x,
           (int)last_click.y + 14, MAROON);
}

/**
 * @brief Draw the queue state, the last click and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("queue %d   events %d", eventq_count(&queue), written),
           40, 40, 16, DARKGRAY);
  draw_marker();
  DrawText("type or click to produce events   Esc: quit", 40, 400, 16, GRAY);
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
  draw_lines();
  draw_hud();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x2B: Events");
  eventq_init(&queue);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
