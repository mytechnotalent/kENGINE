/**
 * @file sky.h
 * @brief Header for the parallax sky offsets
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

#ifndef SKY_H
#define SKY_H

// Full turn in radians.
#define SKY_TAU 6.2831853f
// Pixels the picture moves per full turn: 9 layers of 512 pixels.
#define SKY_TURN 4608.0f
// Pixels per radian.
#define SKY_SCALE (SKY_TURN / SKY_TAU)

/**
 * @brief Offset into a horizontally wrapping layer
 *
 * @param yaw view angle in radians
 * @param walk steps to the right, in world units
 * @param depth distance of the layer, INFINITY for the farthest sky
 * @param size layer width in pixels
 * @return offset in 0..size
 */
float sky_layer(float yaw, float walk, float depth, float size);

/**
 * @brief Screen offset of a single far object such as the sun
 *
 * @param bearing direction of the object in radians
 * @param yaw view angle in radians
 * @return pixels right of the screen center, within half a turn
 */
float sky_object(float bearing, float yaw);

/**
 * @brief Offset with drift over time
 *
 * @param base starting offset
 * @param time seconds
 * @param speed pixels per second
 * @param size layer width
 * @return wrapped offset
 */
float sky_drift(float base, float time, float speed, float size);

#endif // SKY_H
