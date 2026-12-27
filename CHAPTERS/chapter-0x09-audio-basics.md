# Lesson 0x09 - Audio Basics

> **Before you start:** [Lesson 0x08 - Sprite Animation](chapter-0x08-sprite-animation.md)
>
> **Goal:** understand what a sound is to a computer, generate one from math, play it through raylib's audio device, and tell the difference between a fully loaded sound and a streamed music track.
>
> **Files:** [`lessons/0x09-audio-basics/`](../lessons/0x09-audio-basics/)

Controls: `A S D F G H J K` play eight notes, `Up`/`Down` change the master
volume, `Esc` exits.

By the end you will be able to explain what a sample is, what sample rate and
bit depth mean, how a sine wave becomes a pitch, what an envelope does, why
mixing can clip, and how raylib's audio types differ.

## What you need

- Lesson `0x08` finished
- `clang-format` for the format check
- Working speakers or headphones

## What sound is in memory

A microphone turns air pressure into a voltage, and an analog-to-digital
converter measures that voltage thousands of times per second. The result is
**PCM** - pulse-code modulation - a long array of numbers, each one the height
of the wave at that instant.

```
sample rate 44100 Hz -> 44100 numbers per second
one second of mono 16-bit audio -> 44100 * 2 bytes = 88200 bytes
```

Each number here is a `short`: a 16-bit signed integer from `-32768` to
`32767`. Zero is silence, the extremes are the loudest the format can be.

Three ways to get such an array: record it, load it from a file (WAV, OGG,
MP3), or **compute it**. This lesson computes a sine wave:

```
sample(t) = sin(2 * pi * frequency * t) * envelope(t) * 32767 * gain
```

- `sin(...)` oscillates between -1 and 1, `frequency` times per second.
- `envelope` fades the amplitude from 1 toward 0, so the note decays.
- `32767` scales the -1..1 range into 16-bit integer range.
- `gain` leaves headroom so the sum never clips.

```
frequency -> pitch (how high the note is)
amplitude -> loudness (how hard you press)
envelope  -> how the loudness changes over the note's life
```

A pitch is a frequency. A4 is 440 Hz, and every semitone multiplies by
`2^(1/12)`:

```
freq = 440 * 2^(semitone / 12)
```

| semitone | note | frequency |
| --- | --- | --- |
| -12 | A3 | 220.00 Hz |
| 0 | A4 | 440.00 Hz |
| 7 | E5 | 659.26 Hz |
| 12 | A5 | 880.00 Hz |

Twelve semitones double the frequency - an octave. The major scale uses the
semitone offsets `0, 2, 4, 5, 7, 9, 11, 12` - whole, whole, half, whole, whole,
whole, half - which is why this lesson's keys sound like a scale and not like
noise.

## Wave, Sound, Music

raylib has three audio types, and the difference matters:

| Type | Where the data lives | Use |
| --- | --- | --- |
| `Wave` | CPU memory, yours to edit | generating, loading, exporting |
| `Sound` | fully copied into the audio device | short effects: shots, doors, pickups |
| `Music` | streamed from disk in chunks | long tracks: music, ambience |

A `Wave` is an image of audio - like the `Image` in `0x07`. A `Sound` is the
uploaded, ready-to-play version - like a `Texture2D`. A `Music` is the
long-form version that does not fit comfortably in memory all at once.

## New words

| Word | Meaning |
| --- | --- |
| PCM | raw sample values over time |
| sample | one number measuring the wave at one instant |
| sample rate | samples per second (44100) |
| bit depth | bits per sample (16 here) |
| channel | one stream of samples; mono is 1, stereo is 2 |
| frequency | cycles per second, heard as pitch |
| amplitude | sample height, heard as loudness |
| envelope | how amplitude changes over the note |
| clipping | samples exceeding the range and being cut |
| headroom | space left below the maximum |
| mixing | adding several sounds into one buffer |
| voice | one playing instance of a sound |
| latency | delay between playing and hearing |
| stream | decoding audio in chunks while playing |
| semitone | one step on the 12-note scale |

## The code

```
src/
  main.c      <- entry point
  game.c      <- notes, keys and loop
  game.h
  synth.c     <- tone generation and note math
  synth.h
  shape.c     <- key boxes and HUD
  shape.h
tests/
  synth_test.c <- tone, decay, peak and note math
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
// src/synth.h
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
```

```c
// src/synth.c
#include "synth.h"
#include <math.h>
#include <stdlib.h>

// Pi, for the sine.
#define SYNTH_PI 3.14159265f
// Full-scale sample value.
#define SYNTH_MAX 32767.0f
// Headroom so the tone never clips.
#define SYNTH_GAIN 0.5f

void synth_tone(short *out, int count, float freq, float decay) {
  for (int i = 0; i < count; ++i) {
    float t = (float)i / (float)SAMPLE_RATE;
    float env = expf(-t / decay);
    float s = sinf(2.0f * SYNTH_PI * freq * t) * env * SYNTH_MAX * SYNTH_GAIN;
    out[i] = (short)s;
  }
}

int synth_peak(const short *samples, int count) {
  int peak = 0;
  for (int i = 0; i < count; ++i)
    if (abs(samples[i]) > peak)
      peak = abs(samples[i]);
  return peak;
}

float synth_note(int semitone) {
  return 440.0f * powf(2.0f, (float)semitone / 12.0f);
}
```

```c
// src/shape.h
#ifndef SHAPE_H
#define SHAPE_H

// Number of playable keys.
#define NOTES 8

/**
 * @brief Draw the eight key boxes
 *
 * @param none
 * @return none
 */
void shape_keys(void);

/**
 * @brief Draw the master volume and the FPS counter
 *
 * @param volume master volume, 0 to 1
 * @return none
 */
void shape_hud(float volume);

#endif // SHAPE_H
```

```c
// src/shape.c
#include "shape.h"
#include "raylib.h"

/**
 * @brief Draw one key box
 *
 * @param x left edge in pixels
 * @param name key label
 * @return none
 */
static void draw_key(int x, const char *name) {
  DrawRectangle(x, 120, 70, 70, LIGHTGRAY);
  DrawRectangleLines(x, 120, 70, 70, DARKGRAY);
  DrawText(name, x + 28, 140, 24, DARKGRAY);
}

void shape_keys(void) {
  static const char *names[NOTES] = {"A", "S", "D", "F", "G", "H", "J", "K"};
  for (int i = 0; i < NOTES; ++i)
    draw_key(40 + i * 90, names[i]);
}

void shape_hud(float volume) {
  DrawText(TextFormat("master volume: %d%%", (int)(volume * 100.0f)), 10, 40,
           16, DARKGRAY);
  DrawFPS(10, 10);
}
```

```c
// src/game.c
#include "game.h"
#include "synth.h"
#include "shape.h"
#include "raylib.h"
#include <math.h>

// Tone length in samples (half a second).
#define TONE_SAMPLES (SAMPLE_RATE / 2)
// Decay time in seconds.
#define DECAY 0.1f
// Master volume step per key press.
#define VOLUME_STEP 0.1f

// Keys that play each note, in order.
static const int keys[NOTES] = {KEY_A, KEY_S, KEY_D, KEY_F,
                                KEY_G, KEY_H, KEY_J, KEY_K};
// Semitones of the A major scale, one octave.
static const int scale[NOTES] = {0, 2, 4, 5, 7, 9, 11, 12};
// One generated sound per key.
static Sound notes[NOTES];

/**
 * @brief Generate one decaying note
 *
 * @param freq frequency in Hz
 * @return playable sound
 */
static Sound make_note(float freq) {
  short samples[TONE_SAMPLES];
  synth_tone(samples, TONE_SAMPLES, freq, DECAY);
  Wave w = {TONE_SAMPLES, SAMPLE_RATE, 16, 1, samples};
  return LoadSoundFromWave(w);
}

/**
 * @brief Raise and lower the master volume
 *
 * @param none
 * @return none
 */
static void update_volume(void) {
  float v = GetMasterVolume();
  if (IsKeyPressed(KEY_UP))
    SetMasterVolume(fminf(v + VOLUME_STEP, 1.0f));
  if (IsKeyPressed(KEY_DOWN))
    SetMasterVolume(fmaxf(v - VOLUME_STEP, 0.0f));
}

/**
 * @brief Play a note when its key is pressed
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_volume();
  for (int i = 0; i < NOTES; ++i)
    if (IsKeyPressed(keys[i]))
      PlaySound(notes[i]);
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
  shape_keys();
  shape_hud(GetMasterVolume());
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
 * @brief Start the audio device and generate the notes
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  InitAudioDevice();
  SetTargetFPS(60);
  for (int i = 0; i < NOTES; ++i)
    notes[i] = make_note(synth_note(scale[i]));
}

/**
 * @brief Release the sounds, the audio device and the window
 *
 * @param none
 * @return none
 */
static void game_close(void) {
  for (int i = 0; i < NOTES; ++i)
    UnloadSound(notes[i]);
  CloseAudioDevice();
  CloseWindow();
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x09: Audio");
  game_init();
  loop();
  game_close();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x09-audio-basics
make run
```

Press each key in turn. The notes are the A major scale, so they sound like a
scale, not a song.

## Line by line

### `synth_tone`: the math

```c
float t = (float)i / (float)SAMPLE_RATE;
float env = expf(-t / decay);
float s = sinf(2.0f * SYNTH_PI * freq * t) * env * SYNTH_MAX * SYNTH_GAIN;
out[i] = (short)s;
```

Four steps per sample:

1. **Index to time.** `i` counts samples and the device plays `SAMPLE_RATE` of
   them per second, so `t = i / SAMPLE_RATE` is the moment this sample
   represents, in seconds.
2. **Sine.** `sinf` returns the height of a wave between -1 and 1. Its angle is
   `2 * pi * freq * t`; `2 * pi` is one full turn in radians, so the wave
   completes `freq` turns per second. At 440 Hz one turn lasts about 2.27 ms,
   roughly 100 samples.
3. **Envelope.** `expf(-t / decay)` starts at 1 and shrinks smoothly: 37% after
   `decay` seconds, 14% after twice that. It is the note fading away.
4. **Scale.** Sine times envelope is still between -1 and 1. Multiplying by
   `SYNTH_MAX` (32767, the top of the 16-bit signed range) and `SYNTH_GAIN`
   (0.5, headroom), then casting to `short`, stores it as an audio sample.

One cycle of a 440 Hz tone at the start:

| sample | time | sine | stored (approximately) |
| --- | --- | --- | --- |
| 0 | 0 ms | 0 | 0 |
| 25 | 0.57 ms | +1 | +16383 |
| 50 | 1.13 ms | 0 | 0 |
| 75 | 1.70 ms | -1 | -16383 |
| 100 | 2.27 ms | 0 | 0 |

The peaks shrink as the envelope decays. With `DECAY` at 0.1 the envelope at the
end of the half-second note is `exp(-0.5 / 0.1) = exp(-5)`, about 0.007: under 1%
of the start. That matters, because a note cut off while still loud ends with an
audible click.

Why `decay` and not a linear fade? Exponential decay matches how struck strings
and drums lose energy, and it sounds natural.

### `synth_peak`

```c
int peak = 0;
for (int i = 0; i < count; ++i)
  if (abs(samples[i]) > peak)
    peak = abs(samples[i]);
```

Scans the buffer for the largest absolute value. `abs` is for `int`, and a
`short` argument is promoted to `int`, so `-32768` becomes `32768` without
overflow. The peak is how you know a generated sound is not silent and not
clipping.

### `synth_note`

```c
return 440.0f * powf(2.0f, (float)semitone / 12.0f);
```

`powf(base, exponent)` raises a float to a float power. `2^(1/12)` is the
frequency ratio of one semitone; raising it to the semitone count and
multiplying by A4 gives the note. `0` is A4, `12` is A5, `-12` is A3.

### `make_note`

```c
short samples[TONE_SAMPLES];
synth_tone(samples, TONE_SAMPLES, freq, DECAY);
Wave w = {TONE_SAMPLES, SAMPLE_RATE, 16, 1, samples};
return LoadSoundFromWave(w);
```

A local buffer holds half a second - 22050 samples, 44100 bytes on the stack.
The `Wave` struct describes them: frame count, sample rate, bits per sample,
channel count, data pointer. `LoadSoundFromWave` copies the data into the audio
device's buffer and returns a `Sound`. The local array is safe to lose
afterwards because the copy is already made.

### `update_volume`

```c
float v = GetMasterVolume();
SetMasterVolume(fminf(v + VOLUME_STEP, 1.0f));
SetMasterVolume(fmaxf(v - VOLUME_STEP, 0.0f));
```

Read the current volume, change it, clamp it to `0..1`, write it back. `fminf`
and `fmaxf` are the float versions of min and max. Volume is a multiplier applied
to everything, so it is the right place for a global control.

### `update` and the key arrays

```c
for (int i = 0; i < NOTES; ++i)
  if (IsKeyPressed(keys[i]))
    PlaySound(notes[i]);
```

Eight keys in an array, eight sounds in another. The index ties them together:
key `i` plays sound `i`. `IsKeyPressed` fires once per press, so holding a key
does not restart the note every frame.

`PlaySound` does not block. It starts a **voice** that mixes into the output while your loop continues - which is why several different sounds can play at once.

### `game_init` and `game_close`

```c
InitAudioDevice();
```

Must run after `InitWindow` and before any sound is loaded. Cleanup is the
reverse: unload every sound, close the audio device, close the window. Skipping
`UnloadSound` leaks the audio buffers; skipping `CloseAudioDevice` can crash or
hang on exit.

## Under the hood

- raylib's audio backend is **miniaudio**, which on macOS uses **Core Audio**.
  The device asks your program for buffers at the sample rate, and the backend
  mixes every playing `Sound` into them.
- **The audio callback.** Core Audio runs a callback on a real-time thread.
  It must finish quickly: any delay causes a dropout (a click or gap). Mixing
  and copying samples happens there; game logic happens on the main thread.
- **A `Sound` lives entirely in memory** and is mixed by the CPU. It has
  one voice: calling `PlaySound` again restarts it from the beginning. To hear
  the same effect twice at once, make a second voice over the same samples with
  `LoadSoundAlias`.
- **A `Music` value decodes compressed audio** (OGG/MP3) from disk as it plays;
  you must call `UpdateMusicStream` each frame to feed it. That is why music is
  not a `Sound`.
- **The 16-bit samples in a `Wave` are little-endian signed integers.** A WAV
  file is a header plus exactly this array - which is why `ExportWave` can write
  one.
- **Clipping** happens when the mixed sum exceeds the 16-bit range: the values
  are cut off, which sounds like harsh distortion. `SYNTH_GAIN` headroom is the
  cheap insurance, and mixing N sounds needs roughly `1/sqrt(N)` scaling.
- **Latency** is the distance between `PlaySound` and the speaker: buffer size
  divided by sample rate. The log lines show a period of 1323 frames, about
  30 ms at 44100 Hz - small enough to feel immediate, large enough to survive a
  busy CPU.
- **Pitch** is implemented by resampling: playing the same buffer faster raises
  the pitch and shortens the sound.

## Testing

`make test` runs `tests/synth_test.c` against the real `synth.c`:

- the first sample of a sine is 0, and the tone is audible (peak above 1000)
- a fast decay makes the second half quieter than the first
- peak returns the largest absolute value of `{0, -5, 3, -10, 8}` as 10
- an octave up doubles 440 to 880, an octave down halves it to 220

The decay test is the one that catches a sign or envelope mistake.

## Experiments and common mistakes

- **Loading sounds before `InitAudioDevice`.** raylib has no device to upload
  into; call it first.
- **Never calling `UpdateMusicStream`.** Music stutters or stalls while the loop
  runs.
- **Assuming `PlaySound` blocks.** It returns immediately; the sound plays in
  the background.
- **Clipping by mixing too many loud sounds.** Lower the per-sound volume or add
  headroom.
- **Wrong byte order when writing WAV files by hand.** PCM is little-endian.
- **Holding a key and expecting one note.** `IsKeyPressed` fires once; use
  `IsKeyDown` if you want repeats, with your own delay.
- **Losing the audio device on exit.** Close sounds, then the device, then the
  window.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Eight keys play eight rising notes; `K` is one octave above `A`.
- `Up` and `Down` change the volume in the HUD and in your ears.
- A note fades out and ends without a click.
- `make test` finishes without playing anything.

## Exercises

1. Draw the generated waveform on screen: map samples to vertical lines.
2. Add a square wave (`s = sign(sin(...))`) and a sawtooth, and a key to switch.
3. Make a chord by mixing three tones into one buffer and dividing by three.
4. Change `DECAY` and `TONE_SAMPLES` and describe the difference.
5. Load an LMMS OGG export with `LoadSound` instead of generating the tone, and
   compare.
6. Play background music with `LoadMusicStream` and `UpdateMusicStream` in the
   loop.
7. Add a `SetSoundPitch` effect on a held key and explain what pitch does to
   playback speed.
8. Export the generated tone with `ExportWave` and open the WAV in an editor.

## Answers

1. Map sample `i` to `x = i * SCREEN_W / count` and the value to `y = mid - s * 100 / 32767`, then connect neighbors with `DrawLine`.
2. Square: `s = sinf(p) >= 0 ? 1 : -1`. Sawtooth: `x = freq * t; s = 2 * (x - floorf(x + 0.5f))`. Both sound harsher, because sharp corners contain many high frequencies.
3. Add as `int`, divide by 3, then store as `short`. Adding in `short` can overflow and crackle.
4. With decay 0.1 the level after 0.5 s is `e^-5 = 0.0067`, nearly silent. With 0.5 it is `e^-1 = 0.37`, so the sound is cut off and you hear a click.
5. `LoadSound` decodes the whole file into memory. After that a loaded sound and a generated one are played in the same way.
6. Call `PlayMusicStream` once and `UpdateMusicStream` every frame. If you forget the second, the music stops when the first buffers run out.
7. A pitch of 2.0 plays the samples twice as fast: one octave higher and half as long.
8. `ExportWave(w, "tone.wav")` needs the `Wave`, so call it in `make_note` before the samples go out of scope.

## What you learned

- Digital audio is PCM: samples of a wave, thousands per second.
- A sine's frequency is pitch, its amplitude is loudness, and an envelope shapes it over time.
- 16-bit samples range from -32768 to 32767, and mixing can clip them.
- `Wave` is CPU data, `Sound` is a loaded effect, `Music` streams long audio.
- A semitone is `2^(1/12)`, and a major scale is a fixed pattern of semitones.
- The audio device must be initialized after the window and released before it.

## Next

[Lesson 0x0A - Input Mapping](chapter-0x0A-input-mapping.md): turning raw keys
and buttons into named actions the game can rebind.
