# Lesson 0x2C - Audio Mixer

> **Before you start:** [Lesson 0x2B - Event Queue](chapter-0x2B-event-queue.md)
>
> **Goal:** sum several sound sources into one stereo stream with per-channel gain, constant-power pan, mute and a master fader - clamping to [-1, 1] and reporting the peak. The mixer math is pure and tested; the demo draws the mixed waveform and channel levels.
>
> **Files:** [`lessons/0x2C-audio-mixer/`](../lessons/0x2C-audio-mixer/)

Controls: `1`/`2`/`3` mute a channel, `Up`/`Down` change the master gain, `Esc` exits.

By the end you will be able to explain what mixing is, why pan uses a constant-power law, what clipping is and why headroom matters, how stereo interleaving works, and what a peak meter measures.

## What you need

- Lesson `0x2B` finished
- `clang-format` for the format check

## What mixing is

Several sounds play at once: music, footsteps, shots, UI. The **mixer** combines them into one output stream:

```
voice 0 (music)   -- gain, pan --+
voice 1 (shot)    -- gain, pan --+--> sum --> clamp --> stereo out
voice 2 (ui)      -- gain, pan --+
                                 ^
                             master gain
```

Each **channel** has a gain (volume), a pan (left/right), and possibly a mute. The **master** scales everything. The sum can exceed the legal range, so it is clamped, and a **peak meter** reports how large it was before the clamp.

## Signals as floats

Every sample here is a `float` in `[-1, 1]`: 0 silence, +1 and -1 full scale. Working in floats keeps mixing precise; the conversion to 16-bit integers happens at the output (`0x09`, `0x1C`).

Gain is a multiplier:

```
out = in * gain

gain 1.0  -> unchanged
gain 0.5  -> half amplitude (~ -6 dB)
gain 0.0  -> silence
```

Human loudness is logarithmic, so engineers think in decibels: `dB = 20 * log10(gain)`. Half amplitude is about -6 dB, which sounds like half as loud only roughly. The mixer stores linear gain because multiplication is cheap; the UI could show dB.

## Pan laws

Panning distributes one mono source between two speakers. The naive linear version:

```
left  = 1 - (pan + 1) / 2
right = (pan + 1) / 2
```

At center both are 0.5 - and the sound is *quieter* than hard left, because two speakers at half amplitude sum to roughly half power. The perceived loudness dips in the middle.

The **constant-power** law fixes it:

```
angle = (pan + 1) * pi / 4     0 at left, pi/4 center, pi/2 right
left  = cos(angle)
right = sin(angle)
```

`cos² + sin² = 1`, so the total power is constant as you pan:

| pan | left | right |
| --- | --- | --- |
| -1 (left) | 1.000 | 0.000 |
| -0.5 | 0.924 | 0.383 |
| 0 (center) | 0.707 | 0.707 |
| 0.5 | 0.383 | 0.924 |
| 1 (right) | 0.000 | 1.000 |

Center is `0.707` on each side (about -3 dB each), which sums to full power. That is the standard for games and music.

## Summing and clipping

Adding voices:

```
voice0 = 0.8, voice1 = 0.6  -> sum = 1.4
```

1.4 is outside `[-1, 1]`. The output hardware expects that range; values beyond it are **clipped**, either flattened by the clamp or wrapped by integer overflow. Clipping distorts - harsh, buzz-like - and is what you hear when a mix is too loud.

Options:

- **Lower gains** so the sum fits - leave *headroom* (peak at 0.7 instead of 1.0).
- **Clamp** so it never wraps (still distorted, but predictably).
- **Compress or limit** to reduce peaks musically (a later topic).

This mixer measures the peak first and clamps second, so the meter tells you the truth. A peak of 0.8 means there is room to spare, 1.0 is exactly full, and 1.4 means the mix is clipping and by how much. Measured after the clamp, 1.0, 1.4 and 5.0 would all read 1.0, and you could not tell a perfect mix from a ruined one.

## Stereo layout

The output is **interleaved**: left, right, left, right...

```
out: [ L0 ][ R0 ][ L1 ][ R1 ][ L2 ][ R2 ] ...
```

Two floats per frame. Interleaved is what audio devices expect; planar (all left, then all right) is common for DSP but requires conversion at the boundary. Our buffer is `2 * frames` floats.

## Processing in blocks

The mixer processes a block of frames at once, not one sample at a time. Blocks amortize setup (pan gains are computed once per channel per block), fit caches, and match how audio devices request data. The demo uses 512-frame blocks.

## The demo

Three sine sources at 220, 330 and 440 Hz, panned left, center and right. Every frame:

1. Fill the sources for the next block.
2. Mix them into the stereo buffer.
3. Draw the left channel as a waveform and each channel's gain as a bar.

Muting a channel removes it from the mix; changing the master rescales everything. Watch the peak meter pass the 1.0 mark and turn red when all three play at full gain.

## New words

| Word | Meaning |
| --- | --- |
| mixing | summing several signals into one |
| channel | one source with its own gain and pan |
| gain | volume multiplier |
| pan | left/right placement |
| constant-power pan | pan law keeping total power even |
| master | the final gain applied to the mix |
| clipping | samples pushed beyond the legal range |
| headroom | distance from the peak to full scale |
| peak | largest absolute sample |
| dBFS | decibels relative to full scale |
| interleaved | channels alternating per frame |
| block | a batch of frames processed together |

## The code

```
src/
  main.c      <- entry point
  game.c      <- sources, display and meters
  game.h
  mixer.c     <- channels, pan, mix, clamp and peak
  mixer.h
tests/
  mixer_test.c <- init, add, center, left, gain, mute, sum, clip
```

```c
// src/main.c
#include "game.h"

int main(void) { return game_run(); }
```

```c
// src/game.h
#ifndef GAME_H
#define GAME_H

// Window width in pixels.
#define SCREEN_W 800
// Window height in pixels.
#define SCREEN_H 450

/**
 * @brief Open the window, run the game loop and close it
 *
 * @param none
 * @return 0 on success
 */
int game_run(void);

#endif // GAME_H
```

```c
// src/mixer.h
#ifndef MIXER_H
#define MIXER_H

#include <stdbool.h>

// Maximum channels.
#define MIX_MAX 8

/**
 * @brief One mixer channel
 */
typedef struct {
  float gain; // Linear gain 0..1.
  float pan;  // -1 left, 0 center, 1 right.
  bool muted; // Skip this channel.
} channel_t;

/**
 * @brief All mixer state
 */
typedef struct {
  channel_t channels[MIX_MAX]; // Channels.
  int count;                   // Channels in use.
  float master;                // Master gain 0..1.
  float peak;                  // Largest sum in the last mix, before clamping.
} mixer_t;

/**
 * @brief Start with no channels and full master gain
 *
 * @param m mixer
 * @return none
 */
void mixer_init(mixer_t *m);

/**
 * @brief Add a channel at full gain, centered
 *
 * @param m mixer
 * @return channel index, or -1 when full
 */
int mixer_add(mixer_t *m);

/**
 * @brief Channel by index
 *
 * @param m mixer
 * @param i index
 * @return channel, or NULL when out of range
 */
channel_t *mixer_channel(mixer_t *m, int i);

/**
 * @brief Mix mono sources into a stereo buffer
 *
 * @param m mixer
 * @param sources one mono buffer per channel
 * @param voices number of sources
 * @param frames samples per source
 * @param out stereo output, 2 * frames floats
 * @return none
 */
void mixer_mix(mixer_t *m, const float *const *sources, int voices, int frames,
               float *out);

#endif // MIXER_H
```

```c
// src/mixer.c
#include "mixer.h"
#include "raymath.h"
#include <math.h>
#include <string.h>

void mixer_init(mixer_t *m) {
  m->count = 0;
  m->master = 1.0f;
  m->peak = 0.0f;
}

int mixer_add(mixer_t *m) {
  if (m->count >= MIX_MAX)
    return -1;
  m->channels[m->count] = (channel_t){1.0f, 0.0f, false};
  return m->count++;
}

channel_t *mixer_channel(mixer_t *m, int i) {
  if (i < 0 || i >= m->count)
    return NULL;
  return &m->channels[i];
}

/**
 * @brief Constant-power gains for a pan
 *
 * @param pan -1 left to 1 right
 * @param l receives the left gain
 * @param r receives the right gain
 * @return none
 */
static void pan_gains(float pan, float *l, float *r) {
  float a = (Clamp(pan, -1.0f, 1.0f) + 1.0f) * (PI / 4.0f);
  *l = cosf(a), *r = sinf(a);
}

/**
 * @brief Add one mono source to a stereo buffer
 *
 * @param src mono samples
 * @param frames sample count
 * @param out stereo buffer
 * @param l left gain
 * @param r right gain
 * @return none
 */
static void add_voice(const float *src, int frames, float *out, float l,
                      float r) {
  for (int i = 0; i < frames; ++i) {
    out[i * 2] += src[i] * l;
    out[i * 2 + 1] += src[i] * r;
  }
}

/**
 * @brief Mix one channel into the buffer
 *
 * @param c channel
 * @param src mono source
 * @param frames sample count
 * @param out stereo buffer
 * @param master master gain
 * @return none
 */
static void mix_one(const channel_t *c, const float *src, int frames,
                    float *out, float master) {
  float gl, gr;
  pan_gains(c->pan, &gl, &gr);
  if (c->muted || src == NULL)
    return;
  add_voice(src, frames, out, gl * c->gain * master, gr * c->gain * master);
}

/**
 * @brief Clamp one sample to [-1, 1]
 *
 * @param v sample
 * @return clamped sample
 */
static float clamp1(float v) {
  return v < -1.0f ? -1.0f : (v > 1.0f ? 1.0f : v);
}

/**
 * @brief Record the peak, then clamp the buffer
 *
 * @param m mixer
 * @param out stereo buffer
 * @param frames sample count
 * @return none
 */
static void finish(mixer_t *m, float *out, int frames) {
  m->peak = 0.0f;
  for (int i = 0; i < frames * 2; ++i) {
    m->peak = fmaxf(m->peak, fabsf(out[i]));
    out[i] = clamp1(out[i]);
  }
}

void mixer_mix(mixer_t *m, const float *const *sources, int voices, int frames,
               float *out) {
  memset(out, 0, sizeof(float) * (size_t)frames * 2);
  for (int v = 0; v < voices && v < m->count; ++v)
    mix_one(&m->channels[v], sources[v], frames, out, m->master);
  finish(m, out, frames);
}
```

```c
// src/game.c
#include "game.h"
#include "mixer.h"
#include "raylib.h"
#include <math.h>

// Display block in samples.
#define BLOCK 512
// Voices.
#define VOICES 3
// Sample rate.
#define RATE 44100
// Waveform display area.
#define DISP_X 50
#define DISP_W 700
#define DISP_MID 260
#define DISP_H 160
// Frequencies of the three sources.
static const float FREQS[VOICES] = {220.0f, 330.0f, 440.0f};
// Initial pan of each channel.
static const float PANS[VOICES] = {-0.6f, 0.0f, 0.6f};

// Mono sources for the display block.
static float src[VOICES][BLOCK];
// Mixed stereo output.
static float mixed[BLOCK * 2];
// The mixer.
static mixer_t mixer;
// Phase in samples, starting over every second.
static float phase;

/**
 * @brief Fill the three sources with sine waves
 *
 * @param none
 * @return none
 */
static void fill_sources(void) {
  for (int v = 0; v < VOICES; ++v)
    for (int i = 0; i < BLOCK; ++i) {
      float t = (phase + (float)i) / (float)RATE;
      src[v][i] = sinf(2.0f * PI * FREQS[v] * t);
    }
  phase = fmodf(phase + (float)BLOCK, (float)RATE);
}

/**
 * @brief Mix the sources into the display buffer
 *
 * @param none
 * @return none
 */
static void mix_display(void) {
  const float *sources[VOICES] = {src[0], src[1], src[2]};
  mixer_mix(&mixer, sources, VOICES, BLOCK, mixed);
}

/**
 * @brief Toggle channel mutes with 1, 2 and 3
 *
 * @param none
 * @return none
 */
static void update_mutes(void) {
  static const int KEYS[VOICES] = {KEY_ONE, KEY_TWO, KEY_THREE};
  for (int i = 0; i < VOICES; ++i)
    if (IsKeyPressed(KEYS[i]))
      mixer.channels[i].muted = !mixer.channels[i].muted;
}

/**
 * @brief Raise and lower the master gain
 *
 * @param none
 * @return none
 */
static void update_master(void) {
  if (IsKeyPressed(KEY_UP))
    mixer.master = fminf(mixer.master + 0.1f, 1.0f);
  if (IsKeyPressed(KEY_DOWN))
    mixer.master = fmaxf(mixer.master - 0.1f, 0.0f);
}

/**
 * @brief Read the keys and refill the display
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_mutes();
  update_master();
  fill_sources();
  mix_display();
}

/**
 * @brief Draw the mixed waveform
 *
 * @param none
 * @return none
 */
static void draw_wave(void) {
  for (int x = 0; x < DISP_W; ++x) {
    int i = x * BLOCK / DISP_W;
    int y = DISP_MID - (int)(mixed[i * 2] * (float)DISP_H);
    DrawLine(DISP_X + x, DISP_MID, DISP_X + x, y, MAROON);
  }
}

/**
 * @brief Draw one channel row
 *
 * @param i channel index
 * @return none
 */
static void draw_channel(int i) {
  const channel_t *c = &mixer.channels[i];
  int y = 60 + i * 30;
  DrawText(TextFormat("%d gain %.2f pan %.1f %s", i + 1, c->gain, c->pan,
                      c->muted ? "muted" : "on"),
           50, y, 16, c->muted ? GRAY : DARKGRAY);
  DrawRectangle(400, y + 4, (int)(c->gain * 100.0f), 10, MAROON);
}

/**
 * @brief Draw every channel
 *
 * @param none
 * @return none
 */
static void draw_channels(void) {
  for (int i = 0; i < VOICES; ++i)
    draw_channel(i);
}

/**
 * @brief Draw the master and peak meters
 *
 * @param none
 * @return none
 */
static void draw_peak(void) {
  DrawText(TextFormat("master %.2f   peak %.2f", mixer.master, mixer.peak), 50,
           160, 16, DARKGRAY);
  DrawRectangle(50, 180, (int)(fminf(mixer.peak, 1.5f) * 200.0f), 8,
                mixer.peak > 1.0f ? RED : GREEN);
  DrawLine(250, 176, 250, 192, DARKGRAY);
}

/**
 * @brief Draw the channel rows and the meters
 *
 * @param none
 * @return none
 */
static void draw_panels(void) {
  draw_channels();
  draw_peak();
}

/**
 * @brief Draw the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText("1/2/3: mute  up/down: master  Esc: quit", 50, 320, 16, GRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(RAYWHITE);
  draw_wave();
  draw_panels();
  draw_hud();
  EndDrawing();
}

/**
 * @brief Run the game loop until the window closes
 *
 * @param none
 * @return none
 */
static void loop(void) {
  while (!WindowShouldClose()) {
    update();
    draw();
  }
}

/**
 * @brief Open the window and fill the voices
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x2C: Mixer");
  mixer_init(&mixer);
  for (int i = 0; i < VOICES; ++i)
    mixer_add(&mixer), mixer.channels[i].pan = PANS[i];
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x2C-audio-mixer
make run
```

## Line by line

### `mixer_t`

Channels, a count, a master gain and the last peak. `peak` is an output of the mix, not configuration.

### `mixer_add`

Capacity check, then a default channel: full gain, centered, unmuted. Returns the index so callers can tweak it immediately - `mixer_add(&m), mixer.channels[i].pan = ...`.

### `mixer_channel`

Bounds-checked accessor returning a pointer, so callers can change gain, pan and mute. `NULL` out of range.

### `pan_gains`

```c
float a = (Clamp(pan, -1.0f, 1.0f) + 1.0f) * (PI / 4.0f);
*l = cosf(a), *r = sinf(a);
```

Map `-1..1` to `0..pi/2`, then cosine and sine. The clamp keeps out-of-range pans sane. Squared gains sum to 1.

### `add_voice`

The inner loop: for each frame add `src[i] * gain` to the left slot and `src[i] * right` to the right. Interleaved writes at `i * 2` and `i * 2 + 1`. `+=` because other voices are already there.

### `mix_one`

Compute the pan gains, skip muted or missing sources, then add the voice with pan times channel gain times master folded into two numbers. The per-sample loop only multiplies and adds.

### `finish`

Walk the stereo buffer: track the largest absolute value, then clamp the sample to `[-1, 1]`. The order matters. Two full-scale voices on the left add up to 2.0; the peak records 2.0 and the output holds 1.0. Anything above 1.0 on the meter is sound that was cut off.

### `mixer_mix`

Zero the output, mix each channel in order, then finish. Zeroing matters - `+=` needs a start. Channels beyond `voices` or `count` are skipped, so a short source list is safe.

### `fill_sources`

Three sine waves, each at its own frequency, sharing one phase counter converted to seconds. `phase += BLOCK` keeps the waveform continuous between frames.

### `mix_display`

Builds the array of source pointers - the `const float *const *` parameter expects a table of buffers - and calls the mixer for one block.

### `update_mutes` and `update_master`

Keys mutate the mixer's public state. A mute table keyed by index keeps it short.

### `draw_wave` and the meters

The waveform maps block samples to screen columns and draws the left channel. Each channel row shows gain, pan, mute state and a gain bar; the peak meter is a bar 200 pixels long at 1.0, with a tick at that point. It is green up to the tick and red past it, and the drawing stops at 1.5 so the bar stays on its row.

## Under the hood

- **Float vs 16-bit.** Mixing in floats keeps precision while summing many voices; the final conversion scales by 32767 and rounds. Doing it in `short` would clip at every addition.
- **dBFS.** Full scale is 0 dBFS; half is about -6 dBFS. A peak meter in dB is more useful visually than linear, because loudness is logarithmic.
- **Headroom.** Professional mixes aim well below 0 dBFS so transients do not clip. A game mixing many sounds usually sets per-sound gains low and lets the master sit around 0.7.
- **Pan law variants.** Linear, constant-power (-3 dB center), and -4.5 dB compromise laws exist; different DAWs default differently. Constant power is the game standard.
- **Interleaving.** The device wants interleaved stereo; DSP often works planar. Convert at the boundary.
- **SIMD.** The inner loop - load, multiply, add - vectorizes well. A hand-written version could process 4 frames per instruction; the compiler often does it already.
- **Real-time audio.** A device callback asks for blocks at a fixed rate. The game generates blocks on another thread and a lock-free ring connects them; missing a deadline causes an underrun (a click). raylib's `AudioStream` + `UpdateAudioStream` is exactly this pattern, and feeding it every frame is an exercise.
- **Bus graphs.** Real mixers have buses: channels feed groups (SFX, music) which feed the master, each with its own effects. Our flat sum is the first level of that tree.
- **Voice limits.** Many simultaneous sounds are capped; the mixer picks the loudest or oldest to steal.
- **Denormals and NaN.** A source containing NaN poisons the whole mix. Sanitizers and clamping help; a guard `isfinite` is cheap insurance in debug.

## Testing

`make test` runs `tests/mixer_test.c` against the real `mixer.c`:

- a new mixer has no channels, full master and zero peak
- channels are added up to the limit and the accessor is bounds-checked
- center pan gives 0.707 on both sides
- hard left sends everything left
- gain and master scale the output
- a muted channel contributes nothing and leaves the peak at zero
- two different voices add up sample by sample: 0.5 + 0.25 is 0.75, and 0.5 - 0.25 is 0.25
- over-full sums clamp to 1.0 while the peak still reports 2.0

The constant-power test pins the pan law, and the clamp test pins the output range.

## Common mistakes

- **Adding without zeroing the buffer.** Old samples accumulate.
- **Forgetting the clamp.** 16-bit conversion wraps, turning loud into nasty.
- **Clipping every voice.** Mix in floats, clamp once at the end.
- **Linear pan.** The center sounds quieter.
- **Mixing into interleaved buffers with frame/sample confusion.** Index `i * 2`.
- **Measuring the peak after clamping.** It can never show more than 1.0, so it hides clipping.
- **Ignoring a NULL source.** Check before reading.
- **Changing mixer state from the audio thread while the game thread reads it.** Data races; queues and atomics are the fix.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Press `1`, `2` and `3`: the wave becomes a flat line and the peak shows 0.00.
- With all three on, the peak bar is red and passes the mark at 1.0: the peak reads 1.86. Press `Down` five times: at master 0.50 it reads 0.93 and turns green.
- Channel 1 has pan -0.6, so it is louder on the left; the test for hard left shows the extreme case.
- You can say why the peak is measured before the clamp: afterwards it could never be above 1.0.

## Exercises

1. Add a per-channel peak meter.
2. Show gains in dB in the HUD.
3. Add solo (one channel audible, others muted) with a separate flag.
4. Implement a master limiter with soft clipping (`tanh`).
5. Feed the mixed block to raylib's `AudioStream` and hear it.
6. Add a reverb or delay effect on one channel.
7. Compare linear and constant-power pan by ear.
8. Add a bus layer: channels -> SFX bus and music bus -> master.

## Answers

1. Keep a `float peak` in each channel and update it inside `add_voice` with `fmaxf(peak, fabsf(sample * gain))`. A muted channel must be set to 0.
2. `dB = 20 * log10(gain)`. A gain of 1 is 0 dB, 0.5 is about -6 dB, 0.1 is -20 dB. A gain of 0 has no logarithm, so print `-inf`.
3. Add `bool solo`. If any channel has it, play only channels with solo set; otherwise use `muted`. A separate flag matters: when solo ends, every mute is as it was.
4. Replace the clamp by `tanhf(x)`. A sum of 0.5 becomes 0.46, a sum of 2.0 becomes 0.96. It bends the loud parts gently instead of cutting them flat, at the price of changing the quiet ones a little too.
5. Create a stream with `LoadAudioStream(44100, 32, 2)`, start it, and when `IsAudioStreamProcessed` is true, mix a block and pass it to `UpdateAudioStream`. The phase must continue from block to block, or you hear clicks.
6. A delay keeps the last 0.3 seconds, which are 13,230 samples, in a ring. The output is the input plus half of the old sample, and that output goes back into the ring. Each echo is half as loud as the one before.
7. Linear pan gives 0.5 on both sides in the middle, constant power gives 0.707. Move a sound from left to right: with linear pan it seems to sink in the middle, because the power there is only half.
8. Mix the channels of each group into a buffer of its own, multiply by the gain of the bus, and add the buses together. One slider can then lower all effects and leave the music alone.

## What you learned

- A mixer sums sources into one stream with per-channel gain, pan, mute and a master.
- Constant-power panning keeps perceived loudness even across the stereo field.
- Summing can exceed the legal range; record the peak, then clamp once at the end.
- Stereo output is interleaved pairs, processed in blocks.
- Peak and headroom tell you when the mix is too hot.
- Mixing in floats preserves precision; the device format is a boundary conversion.

## Next

[Lesson 0x2D - Shaders](chapter-0x2D-shaders.md): writing GLSL that runs on
every pixel, and feeding it uniforms from the game.
