/**
 * @file ddraw.c
 * @brief The debug draw queue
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

#include "ddraw.h"
#include "raylib.h"
#include <stddef.h>

void ddraw_init(ddraw_t *d) {
  d->count = 0;
  d->enabled = true;
}

void ddraw_clear(ddraw_t *d) { d->count = 0; }

/**
 * @brief Reserve one command
 *
 * @param d queue
 * @param kind command kind
 * @return command, or NULL when full
 */
static debug_cmd_t *push(ddraw_t *d, debug_kind_t kind) {
  if (d->count >= DDRAW_MAX)
    return NULL;
  debug_cmd_t *c = &d->items[d->count++];
  c->kind = kind, c->color = WHITE, c->text = NULL;
  c->a = (Vector3){0}, c->b = (Vector3){0};
  return c;
}

bool ddraw_line(ddraw_t *d, Vector3 a, Vector3 b, Color c) {
  debug_cmd_t *cmd = push(d, DEBUG_LINE);
  if (cmd == NULL)
    return false;
  cmd->a = a, cmd->b = b, cmd->color = c;
  return true;
}

bool ddraw_box(ddraw_t *d, Vector3 center, Vector3 size, Color c) {
  debug_cmd_t *cmd = push(d, DEBUG_BOX);
  if (cmd == NULL)
    return false;
  cmd->a = center, cmd->b = size, cmd->color = c;
  return true;
}

bool ddraw_sphere(ddraw_t *d, Vector3 center, float radius, Color c) {
  debug_cmd_t *cmd = push(d, DEBUG_SPHERE);
  if (cmd == NULL)
    return false;
  cmd->a = center, cmd->b.x = radius, cmd->color = c;
  return true;
}

bool ddraw_text(ddraw_t *d, Vector3 at, const char *text, Color c) {
  debug_cmd_t *cmd = push(d, DEBUG_TEXT);
  if (cmd == NULL)
    return false;
  cmd->a = at, cmd->text = text, cmd->color = c;
  return true;
}

/**
 * @brief Draw one 3D command
 *
 * @param c command
 * @return none
 */
static void draw_one(const debug_cmd_t *c) {
  if (c->kind == DEBUG_LINE)
    DrawLine3D(c->a, c->b, c->color);
  else if (c->kind == DEBUG_BOX)
    DrawCubeWiresV(c->a, c->b, c->color);
  else if (c->kind == DEBUG_SPHERE)
    DrawSphereWires(c->a, c->b.x, 8, 8, c->color);
}

void ddraw_render3d(const ddraw_t *d) {
  if (!d->enabled)
    return;
  for (int i = 0; i < d->count; ++i)
    if (d->items[i].kind != DEBUG_TEXT)
      draw_one(&d->items[i]);
}

bool ddraw_in_front(Vector3 at, Camera3D cam) {
  Vector3 look = {cam.target.x - cam.position.x, cam.target.y - cam.position.y,
                  cam.target.z - cam.position.z};
  Vector3 to = {at.x - cam.position.x, at.y - cam.position.y,
                at.z - cam.position.z};
  return look.x * to.x + look.y * to.y + look.z * to.z > 0.0f;
}

/**
 * @brief Draw one label at its projected position
 *
 * @param c text command
 * @param cam camera
 * @return none
 */
static void draw_label(const debug_cmd_t *c, Camera3D cam) {
  if (!ddraw_in_front(c->a, cam))
    return;
  Vector2 p = GetWorldToScreen(c->a, cam);
  DrawText(c->text, (int)p.x, (int)p.y, 16, c->color);
}

void ddraw_render2d(const ddraw_t *d, Camera3D cam) {
  if (!d->enabled)
    return;
  for (int i = 0; i < d->count; ++i)
    if (d->items[i].kind == DEBUG_TEXT)
      draw_label(&d->items[i], cam);
}
