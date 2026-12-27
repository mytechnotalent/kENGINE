#!/bin/sh
# =============================================================
# FILE: make_sfx.sh
#
# DESCRIPTION:
# Generate the four placeholder sounds of Lesson 0xAC with sox.
#
# BRIEF:
# These are not LMMS exports. They are short synthetic sounds
# that hold the final file names until real ones replace them.
#
# USAGE: sh tools/make_sfx.sh
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 26, 2026
# UPDATE DATE: December 26, 2026
# =============================================================
set -e
OUT=assets/sfx
mkdir -p "$OUT"
make_one() {
  name=$1
  shift
  sox -R -n -r 22050 -c 1 -C 0 "$OUT/$name.ogg" synth "$@"
}
make_one shot 0.18 whitenoise fade l 0 0.18 0.17 lowpass 3500 gain -n -4
make_one hit 0.12 sine 220:70 fade l 0 0.12 0.11 gain -n -4
make_one pickup 0.22 square 660:1320 fade l 0.005 0.22 0.15 gain -n -12
make_one door 0.45 triangle 90:140 fade l 0.02 0.45 0.2 gain -n -6
