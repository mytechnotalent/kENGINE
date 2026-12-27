/**
 * @file player.c
 * @brief The demo player: movement, damage and pickups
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

#include "player.h"
#include "game.h"
#include "raymath.h"

// Player speed in pixels per second.
#define SPEED 200.0f

void player_init(player_t *p, Vector2 pos) {
  p->pos = pos;
  p->status = (status_t){100.0f, 50.0f, 8, 30};
}

void player_move(player_t *p, Vector2 dir, float dt) {
  Vector2 step = Vector2Scale(Vector2Normalize(dir), SPEED * dt);
  p->pos.x = Clamp(p->pos.x + step.x, 0.0f, SCREEN_W - PLAYER_SIZE);
  p->pos.y = Clamp(p->pos.y + step.y, 0.0f, SCREEN_H - PLAYER_SIZE);
}

void player_hurt(player_t *p, float amount) {
  p->status.hp = Clamp(p->status.hp - amount, 0.0f, HUD_FULL);
}

void player_heal(player_t *p, float amount) {
  p->status.hp = Clamp(p->status.hp + amount, 0.0f, HUD_FULL);
}

void player_add_armor(player_t *p, float amount) {
  p->status.armor = Clamp(p->status.armor + amount, 0.0f, HUD_FULL);
}

void player_add_ammo(player_t *p, int shells) {
  int total = p->status.ammo + shells;
  p->status.ammo = total > p->status.ammo_max ? p->status.ammo_max : total;
}
