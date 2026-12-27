/**
 * @file campaign.c
 * @brief Campaign content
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

#include "campaign.h"
#include <stdio.h>
#include <string.h>

void campaign_init(campaign_t *c) { c->count = 0; }

bool campaign_add(campaign_t *c, const char *name) {
  if (name == NULL || name[0] == '\0' || c->count >= CAMPAIGN_MAX)
    return false;
  snprintf(c->levels[c->count].name, CAMPAIGN_NAME, "%s", name);
  c->count++;
  return true;
}

const char *campaign_get(const campaign_t *c, int index) {
  if (index < 0 || index >= c->count)
    return NULL;
  return c->levels[index].name;
}

bool campaign_valid(const campaign_t *c) { return c->count > 0; }
