/**
 * @file json_test.c
 * @brief Tests for the JSON parser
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

#include "json.h"
#include <assert.h>
#include <string.h>

/**
 * @brief A bare number parses as the root
 *
 * @param none
 * @return none
 */
static void test_scalars(void) {
  static json_t j;
  assert(json_parse(&j, "42"));
  assert(json_root(&j)->type == JSON_NUM);
  assert(json_number(json_root(&j), 0) == 42);
}

/**
 * @brief A string is copied out of the source
 *
 * @param none
 * @return none
 */
static void test_string(void) {
  static json_t j;
  char buf[16];
  assert(json_parse(&j, "\"hello\""));
  assert(json_string(json_root(&j), buf, sizeof(buf)) != NULL);
  assert(strcmp(buf, "hello") == 0);
}

/**
 * @brief Array elements are found by index
 *
 * @param none
 * @return none
 */
static void test_array(void) {
  static json_t j;
  assert(json_parse(&j, "[1, 2, 3]"));
  const json_node_t *a = json_root(&j);
  assert(json_child_count(&j, a) == 3);
  assert(json_number(json_at(&j, a, 2), 0) == 3);
  assert(json_at(&j, a, 3) == NULL);
}

/**
 * @brief Object members are found by key, nested values included
 *
 * @param none
 * @return none
 */
static void test_object(void) {
  static json_t j;
  assert(json_parse(&j, "{\"a\": 1, \"b\": [true, null]}"));
  const json_node_t *o = json_root(&j);
  assert(json_number(json_get(&j, o, "a"), 0) == 1);
  assert(json_child_count(&j, json_get(&j, o, "b")) == 2);
  assert(json_get(&j, o, "missing") == NULL);
}

/**
 * @brief Broken documents are rejected
 *
 * @param none
 * @return none
 */
static void test_malformed(void) {
  static json_t j;
  assert(!json_parse(&j, "{"));
  assert(!json_parse(&j, "[1,]"));
  assert(!json_parse(&j, "1 2") && json_root(&j) == NULL);
  assert(!json_parse(&j, "\"unterminated"));
  assert(!json_parse(&j, ""));
}

/**
 * @brief An escaped quote does not end a string
 *
 * @param none
 * @return none
 */
static void test_escape(void) {
  static json_t j;
  char buf[16];
  assert(json_parse(&j, "{\"a\":\"x\\\"y\"}"));
  json_string(json_get(&j, json_root(&j), "a"), buf, sizeof(buf));
  assert(strcmp(buf, "x\\\"y") == 0);
  assert(!json_parse(&j, "\"abc\\"));
}

/**
 * @brief Only JSON number spellings are accepted
 *
 * @param none
 * @return none
 */
static void test_numbers(void) {
  static json_t j;
  assert(json_parse(&j, "-1.5e2"));
  assert(json_number(json_root(&j), 0) == -150);
  assert(!json_parse(&j, "0x10") && !json_parse(&j, "-nan"));
}

/**
 * @brief Reading through a missing node is safe
 *
 * @param none
 * @return none
 */
static void test_missing_node(void) {
  static json_t j;
  assert(json_parse(&j, "{}"));
  assert(json_get(&j, NULL, "a") == NULL && json_at(&j, NULL, 0) == NULL);
  assert(json_child_count(&j, NULL) == 0);
}

/**
 * @brief Nesting beyond the limit is refused, not recursed into
 *
 * @param none
 * @return none
 */
static void test_depth(void) {
  static json_t j;
  static char deep[20001];
  memset(deep, '[', sizeof(deep) - 1);
  assert(!json_parse(&j, deep));
}

int main(void) {
  test_scalars(), test_string(), test_array();
  test_object(), test_malformed();
  test_escape(), test_numbers();
  test_missing_node(), test_depth();
  return 0;
}
