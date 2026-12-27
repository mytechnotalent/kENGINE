/**
 * @file darray_test.c
 * @brief Tests for the growable array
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

#include "darray.h"
#include <assert.h>

/**
 * @brief A two-field element
 */
typedef struct {
  int x, y;
} pair_t;

/**
 * @brief An initialized empty array
 *
 * @param elem size of one element
 * @return array ready to free
 */
static darray_t new_array(size_t elem) {
  darray_t a;
  darray_init(&a, elem);
  return a;
}

/**
 * @brief A new array is empty
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  darray_t a = new_array(sizeof(int));
  assert(a.count == 0 && a.capacity == 0 && a.data == NULL);
  darray_free(&a);
}

/**
 * @brief Pushed values are copied and readable
 *
 * @param none
 * @return none
 */
static void test_push(void) {
  darray_t a = new_array(sizeof(int));
  for (int i = 0; i < 3; ++i)
    darray_push(&a, &i);
  assert(a.count == 3);
  assert(*(int *)darray_at(&a, 1) == 1);
  darray_free(&a);
}

/**
 * @brief Assert that element i holds the number i
 *
 * @param a array of int
 * @return none
 */
static void check_numbers(darray_t *a) {
  for (int i = 0; i < a->count; ++i)
    assert(*(int *)darray_at(a, i) == i);
}

/**
 * @brief Growth keeps every old value
 *
 * @param none
 * @return none
 */
static void test_growth(void) {
  darray_t a = new_array(sizeof(int));
  for (int i = 0; i < 100; ++i)
    darray_push(&a, &i);
  assert(a.count == 100 && a.capacity >= 100);
  check_numbers(&a);
  darray_free(&a);
}

/**
 * @brief Out-of-range indices return NULL
 *
 * @param none
 * @return none
 */
static void test_bounds(void) {
  darray_t a = new_array(sizeof(int));
  int v = 5;
  assert(darray_at(&a, 0) == NULL);
  darray_push(&a, &v);
  assert(darray_at(&a, -1) == NULL && darray_at(&a, 1) == NULL);
  darray_free(&a);
}

/**
 * @brief Clear keeps the storage but drops the count
 *
 * @param none
 * @return none
 */
static void test_clear(void) {
  darray_t a = new_array(sizeof(int));
  int v = 7;
  darray_push(&a, &v);
  darray_clear(&a);
  assert(a.count == 0 && a.capacity > 0);
  darray_free(&a);
}

/**
 * @brief Multi-field elements survive the copy
 *
 * @param none
 * @return none
 */
static void test_struct(void) {
  darray_t a = new_array(sizeof(pair_t));
  pair_t p = {3, 4};
  darray_push(&a, &p);
  pair_t *q = darray_at(&a, 0);
  assert(q->x == 3 && q->y == 4);
  darray_free(&a);
}

/**
 * @brief An element of the array can be pushed again while it grows
 *
 * @param none
 * @return none
 */
static void test_self_push(void) {
  darray_t a = new_array(sizeof(int));
  for (int i = 0; i < DARRAY_FIRST; ++i)
    darray_push(&a, &i);
  darray_push(&a, darray_at(&a, 3));
  assert(*(int *)darray_at(&a, DARRAY_FIRST) == 3);
  darray_free(&a);
}

int main(void) {
  test_init(), test_push(), test_growth();
  test_bounds(), test_clear(), test_struct(), test_self_push();
  return 0;
}
