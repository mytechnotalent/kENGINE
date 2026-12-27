/**
 * @file prof.h
 * @brief Header for the rolling timing samples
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

#ifndef PROF_H
#define PROF_H

// Number of samples kept per timer.
#define PROF_SAMPLES 120

/**
 * @brief Rolling samples of one timing section, in milliseconds
 */
typedef struct {
  float samples[PROF_SAMPLES]; // Newest overwrites oldest.
  int count;                   // Valid samples.
  int next;                    // Next slot to write.
} prof_t;

/**
 * @brief Forget every sample
 *
 * @param p timer
 * @return none
 */
void prof_init(prof_t *p);

/**
 * @brief Record one measurement
 *
 * @param p timer
 * @param ms duration in milliseconds
 * @return none
 */
void prof_add(prof_t *p, float ms);

/**
 * @brief Mean of the kept samples
 *
 * @param p timer
 * @return average in milliseconds, 0 when empty
 */
float prof_avg(const prof_t *p);

/**
 * @brief Largest kept sample
 *
 * @param p timer
 * @return maximum in milliseconds
 */
float prof_max(const prof_t *p);

/**
 * @brief Smallest kept sample
 *
 * @param p timer
 * @return minimum in milliseconds
 */
float prof_min(const prof_t *p);

/**
 * @brief How many samples exceeded a budget
 *
 * @param p timer
 * @param ms budget in milliseconds
 * @return number of samples above it
 */
int prof_over(const prof_t *p, float ms);

#endif // PROF_H
