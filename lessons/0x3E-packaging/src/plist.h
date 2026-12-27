/**
 * @file plist.h
 * @brief Header for the Info.plist writer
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

#ifndef PLIST_H
#define PLIST_H

#include <stdbool.h>

// Maximum plist length.
#define PLIST_MAX 1024

/**
 * @brief Values written into Info.plist
 */
typedef struct {
  const char *name;      // Display name.
  const char *exe;       // Executable file name.
  const char *bundle_id; // Reverse-DNS identifier.
  const char *version;   // Version string.
} app_info_t;

/**
 * @brief Whether a bundle identifier is acceptable
 *
 * Lowercase letters, digits, dots and hyphens, at least one dot, and no
 * leading or trailing dot.
 *
 * @param id identifier
 * @return true when valid
 */
bool app_id_ok(const char *id);

/**
 * @brief Whether a version string is acceptable
 *
 * Digits and dots only, at most seven characters, no leading or trailing
 * dot.
 *
 * @param v version
 * @return true when valid
 */
bool version_ok(const char *v);

/**
 * @brief Escape XML text
 *
 * Escapes `&` and `<`, the two characters that are not allowed raw.
 *
 * @param in input
 * @param out destination
 * @param cap capacity of out
 * @return bytes written, or -1 when it does not fit
 */
int xml_escape(const char *in, char *out, int cap);

/**
 * @brief Write the Info.plist XML
 *
 * The caller is expected to have validated the id and version with
 * app_id_ok and version_ok.
 *
 * @param buf destination
 * @param cap capacity
 * @param info values
 * @return length written, or -1 when it does not fit
 */
int plist_write(char *buf, int cap, const app_info_t *info);

#endif // PLIST_H
