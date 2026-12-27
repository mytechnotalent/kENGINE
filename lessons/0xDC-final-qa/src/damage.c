/**
 * @file damage.c
 * @brief Damage save files on purpose
 * @author Kevin Thomas
 * @date December 26, 2026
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

#include "damage.h"
#include "codec.h"
#include "soak.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>

// Files of the test.
#define GOOD_FILE "build/good.sav"
#define BAD_FILE "build/bad.sav"
// Seed of the damage.
#define DAMAGE_SEED 2026u

// A good file, a damaged copy, and the game loaded from it.
static uint8_t good[SAVE_MAX], bad[SAVE_MAX];
static flow_t flow;
static sim_t loaded;

/**
 * @brief Save the game and read the file back as bytes
 *
 * @param f run
 * @param s simulation
 * @return number of bytes, 0 on failure
 */
static size_t take(const flow_t *f, const sim_t *s) {
  FILE *file = save_write(GOOD_FILE, f, s) ? fopen(GOOD_FILE, "rb") : NULL;
  if (file == NULL)
    return 0;
  size_t n = fread(good, 1, SAVE_MAX, file);
  return fclose(file) == 0 ? n : 0;
}

/**
 * @brief Write the damaged copy
 *
 * @param n number of bytes
 * @return true on success
 */
static bool put(size_t n) {
  FILE *file = fopen(BAD_FILE, "wb");
  if (file == NULL)
    return false;
  bool ok = fwrite(bad, 1, n, file) == n;
  return fclose(file) == 0 && ok;
}

/**
 * @brief Change one bit before the checksum
 *
 * @param r chance
 * @param n number of bytes in the file
 * @return none
 */
static void spoil(rng_t *r, size_t n) {
  memcpy(bad, good, n);
  int at = rng_range(r, 0, (int)n - 5), bit = rng_range(r, 0, 7);
  bad[at] ^= (uint8_t)(1u << bit);
}

/**
 * @brief Write a checksum that fits the damaged bytes
 *
 * @param n number of bytes in the file
 * @return none
 */
static void repair_crc(size_t n) {
  codec_t end = {bad, n, n - 4, true, true};
  uint32_t crc = codec_crc(bad, n - 4);
  codec_u32(&end, &crc);
}

/**
 * @brief Try to load the damaged file
 *
 * @param d counters
 * @param n number of bytes
 * @return none
 */
static void judge(damage_t *d, size_t n) {
  bool ok = put(n) && save_read(BAD_FILE, &flow, &loaded);
  d->refused += !ok, d->accepted += ok;
  d->impossible += ok && soak_broken(&loaded) != NULL;
}

damage_t damage_try(const flow_t *f, const sim_t *s, int rounds, bool repair) {
  damage_t d = {0};
  rng_t r = {DAMAGE_SEED};
  size_t n = take(f, s);
  for (int i = 0; n > 8 && i < rounds; ++i)
    spoil(&r, n), repair ? repair_crc(n) : (void)0, judge(&d, n);
  return d;
}
