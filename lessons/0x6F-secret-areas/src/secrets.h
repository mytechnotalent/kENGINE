/**
 * @file secrets.h
 * @brief Header for secret tracking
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

#ifndef SECRETS_H
#define SECRETS_H

#include <stdbool.h>

// Maximum tracked secrets.
#define SECRET_MAX 8

/**
 * @brief Which areas are secret and which were found
 */
typedef struct {
  bool secret[SECRET_MAX]; // Ids marked secret.
  bool found[SECRET_MAX];  // Ids entered.
  int total;               // Marked count.
  int hits;                // Found count.
} secrets_t;

/**
 * @brief Clear all tracking
 *
 * @param s secrets
 * @return none
 */
void secrets_init(secrets_t *s);

/**
 * @brief Mark an id as secret
 *
 * @param s secrets
 * @param id id, 1..SECRET_MAX-1
 * @return false on an invalid or already-marked id
 */
bool secrets_mark(secrets_t *s, int id);

/**
 * @brief Record entering an id
 *
 * @param s secrets
 * @param id id
 * @return true only the first time a marked id is entered
 */
bool secrets_enter(secrets_t *s, int id);

/**
 * @brief Fraction of secrets found
 *
 * @param s secrets
 * @return 0..1, 0 when nothing is marked
 */
float secrets_fraction(const secrets_t *s);

#endif // SECRETS_H
