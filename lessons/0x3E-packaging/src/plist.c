/**
 * @file plist.c
 * @brief The Info.plist writer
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

#include "plist.h"
#include <stdio.h>
#include <string.h>

// Characters allowed in an identifier.
#define ID_CHARS "abcdefghijklmnopqrstuvwxyz0123456789.-"
// Characters allowed in a version.
#define VER_CHARS "0123456789."

// Template with slots for executable, id, name and version.
static const char *TEMPLATE =
    "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
    "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" "
    "\"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
    "<plist version=\"1.0\">\n"
    "<dict>\n"
    "  <key>CFBundleExecutable</key><string>%s</string>\n"
    "  <key>CFBundleIdentifier</key><string>%s</string>\n"
    "  <key>CFBundleName</key><string>%s</string>\n"
    "  <key>CFBundlePackageType</key><string>APPL</string>\n"
    "  <key>CFBundleShortVersionString</key><string>%s</string>\n"
    "</dict>\n"
    "</plist>\n";

bool app_id_ok(const char *id) {
  size_t n = strlen(id);
  if (n == 0 || strspn(id, ID_CHARS) != n)
    return false;
  return id[0] != '.' && id[n - 1] != '.' && strchr(id, '.') != NULL;
}

bool version_ok(const char *v) {
  size_t n = strlen(v);
  if (n == 0 || n > 7 || strspn(v, VER_CHARS) != n)
    return false;
  return v[0] != '.' && v[n - 1] != '.';
}

/**
 * @brief Escape one character
 *
 * @param c character
 * @param out destination
 * @return bytes written
 */
static int escape_char(char c, char *out) {
  const char *rep = c == '&' ? "&amp;" : (c == '<' ? "&lt;" : NULL);
  if (rep == NULL)
    return out[0] = c, 1;
  memcpy(out, rep, strlen(rep));
  return (int)strlen(rep);
}

/**
 * @brief Escape characters into a buffer
 *
 * @param in input
 * @param out output
 * @param cap capacity
 * @return characters written, -1 when it does not fit
 */
static int escape_all(const char *in, char *out, int cap) {
  int n = 0;
  for (; *in && n + 6 < cap; ++in)
    n += escape_char(*in, out + n);
  return *in ? -1 : n;
}

int xml_escape(const char *in, char *out, int cap) {
  int n = escape_all(in, out, cap);
  if (n < 0)
    return -1;
  out[n] = '\0';
  return n;
}

int plist_write(char *buf, int cap, const app_info_t *info) {
  char name[128], exe[128], bid[128];
  if (xml_escape(info->name, name, sizeof(name)) < 0 ||
      xml_escape(info->exe, exe, sizeof(exe)) < 0 ||
      xml_escape(info->bundle_id, bid, sizeof(bid)) < 0)
    return -1;
  return snprintf(buf, (size_t)cap, TEMPLATE, exe, bid, name, info->version);
}
