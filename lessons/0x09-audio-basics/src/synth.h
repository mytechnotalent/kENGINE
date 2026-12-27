/**
 * @file synth.h
 * @brief Header for PCM tone generation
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

#ifndef SYNTH_H
#define SYNTH_H

// Audio sample rate in Hz.
#define SAMPLE_RATE 44100

/**
 * @brief Fill a buffer with a decaying sine tone
 *
 * @param out sample buffer
 * @param count number of samples
 * @param freq frequency in Hz
 * @param decay seconds of decay
 * @return none
 */
void synth_tone(short *out, int count, float freq, float decay);

/**
 * @brief Peak absolute sample value
 *
 * @param samples sample buffer
 * @param count number of samples
 * @return peak, 0 for silence
 */
int synth_peak(const short *samples, int count);

/**
 * @brief Frequency of a semitone offset from A4
 *
 * @param semitone offset, 0 is A4 (440 Hz)
 * @return frequency in Hz
 */
float synth_note(int semitone);

#endif // SYNTH_H
