# Lesson 0x53 - Post FX Chain

> **Before you start:** [Lesson 0x52 - Render Scale](chapter-0x52-render-scale.md)
>
> **Goal:** run several post effects in sequence through two ping-pong targets, with a data-driven chain that decides which pass reads and writes where. Invert, grayscale and vignette can be toggled independently; the scheduler is tested with a recording callback.
>
> **Files:** [`lessons/0x53-post-fx-chain/`](../lessons/0x53-post-fx-chain/)

Controls: `1` invert, `2` gray, `3` vignette, `Esc` exits.

By the end you will be able to explain why post effects ping-pong, how a pass list is scheduled, why the final target depends on the number of enabled passes, and why the chain knows nothing about the GPU.

## What you need

- Lessons `0x4D` (post-processing) and `0x52` (render scale) finished
- `clang-format` for the format check

## Why a chain

One effect is easy; several interact:

```
scene -> invert -> gray -> vignette -> screen
```

Order changes the result (invert and vignette do not commute: inverting after darkening differs from darkening after inverting), effects are toggled at run time (settings, debugging, quality levels), and some effects feed others (bloom is a blur plus an add).

So the effects become a **list** and the renderer **walks** it.

## Ping-pong

A pass reads a texture and writes a texture. It cannot do both to the same image - the GPU forbids reading and writing the same texture in one draw (undefined results, feedback). So you need two targets:

```
A holds the scene
pass 1: read A -> write B
pass 2: read B -> write A
pass 3: read A -> write B
```

After each pass, swap source and destination. With an even number of passes the image ends in A; with an odd number, in B. That is why the chain tracks `src` and why the HUD shows it.

## The chain as data

```c
typedef struct {
  int effect; // Effect id.
  bool on;    // Enabled.
} chain_step_t;

typedef struct {
  chain_step_t steps[CHAIN_MAX];
  int count;
  int src; // Image is here.
  int dst; // Write here.
} chain_t;
```

`chain_run` first resets the pair to 0 and 1, because the game draws every new scene into target 0. Without the reset, a chain with one pass would end frame 1 with the image in target 1 and start frame 2 by reading target 1: last frame's picture. The new scene would be ignored and the old one inverted again, and the screen would flicker.

Then it walks the steps, runs the enabled ones through a callback, and swaps:

```c
static int run_one(chain_t *c, const chain_step_t *s, chain_pass_fn fn,
                   void *user) {
  if (!s->on)
    return 0;
  fn(s->effect, c->src, c->dst, user);
  swap(c);
  return 1;
}
```

The callback signature is `(effect, from, to, user)` - the chain knows nothing about shaders, render textures or raylib. The game's callback does the GPU work; the test's callback records the calls. That separation is what makes the scheduler testable.

## Order matters

With invert, gray and vignette:

```
invert then gray:   gray(1 - c)
gray then invert:   1 - gray(c)      (equal - they commute)
vignette then invert: 1 - c * v
invert then vignette: (1 - c) * v     (different - they do not)
```

So the list order is part of the effect. The demo keeps the order fixed. To see the difference, swap two `chain_add` calls in `build_chain`.

## One shader, an effect uniform

Instead of three shaders, the demo uses one fragment shader with an `int effect` uniform:

```glsl
if (effect == 0) col = 1.0 - col;
else if (effect == 1) col = vec3(dot(col, vec3(0.299, 0.587, 0.114)));
else { vec2 d = fragTexCoord - 0.5; col *= max(0.0, 1.0 - dot(d, d) * 2.0); }
```

The branch runs per pixel; with three cheap effects that is fine. Many effects or expensive ones argue for separate compiled shaders - a permutation trade discussed in `0x2D`.

## The demo

The scene renders into target A, the chain runs (each enabled effect is a fullscreen pass through the shader), and the result is presented from `chain.src`. Pressing `1`/`2`/`3` toggles a step; the HUD lists them and shows the final target.

## New words

| Word | Meaning |
| --- | --- |
| post FX chain | ordered list of fullscreen effects |
| ping-pong | alternating read and write targets |
| pass | one fullscreen effect application |
| scheduler | code deciding which passes run and where |
| callback | function the chain calls per pass |
| commutativity | whether order changes the result |
| uniform branch | shader branch on a uniform value |
| permutation | separate compiled shader variant |
| transient target | a texture reused by later passes |
| render graph | passes plus their resource dependencies |

## The code

```
src/
  main.c      <- entry point
  game.c      <- targets, shader, passes and toggles
  game.h
  chain.c     <- steps, toggles and ping-pong scheduling
  chain.h
tests/
  chain_test.c <- init, add, toggle, run, odd, empty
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
// src/chain.h
#ifndef CHAIN_H
#define CHAIN_H

#include <stdbool.h>

// Maximum passes in one chain.
#define CHAIN_MAX 8

/**
 * @brief One effect pass
 */
typedef struct {
  int effect; // Effect id, usually a shader index.
  bool on;    // Enabled.
} chain_step_t;

/**
 * @brief Ping-pong chain state
 */
typedef struct {
  chain_step_t steps[CHAIN_MAX]; // Passes in order.
  int count;                     // Steps added.
  int src;                       // Target holding the image.
  int dst;                       // Target to write.
} chain_t;

/**
 * @brief Callback run for each enabled pass
 */
typedef void (*chain_pass_fn)(int effect, int from, int to, void *user);

/**
 * @brief Start with the image in target 0
 *
 * @param c chain
 * @return none
 */
void chain_init(chain_t *c);

/**
 * @brief Append a pass
 *
 * @param c chain
 * @param s step
 * @return false when full
 */
bool chain_add(chain_t *c, chain_step_t s);

/**
 * @brief Enable or disable one pass
 *
 * @param c chain
 * @param i index
 * @return false when out of range
 */
bool chain_toggle(chain_t *c, int i);

/**
 * @brief Run the enabled passes, ping-ponging between targets
 *
 * @param c chain
 * @param fn callback per pass
 * @param user passed to the callback
 * @return number of passes run
 */
int chain_run(chain_t *c, chain_pass_fn fn, void *user);

#endif // CHAIN_H
```

```c
// src/chain.c
#include "chain.h"

void chain_init(chain_t *c) {
  c->count = 0;
  c->src = 0;
  c->dst = 1;
}

bool chain_add(chain_t *c, chain_step_t s) {
  if (c->count >= CHAIN_MAX)
    return false;
  c->steps[c->count++] = s;
  return true;
}

bool chain_toggle(chain_t *c, int i) {
  if (i < 0 || i >= c->count)
    return false;
  c->steps[i].on = !c->steps[i].on;
  return true;
}

/**
 * @brief Exchange the source and destination targets
 *
 * @param c chain
 * @return none
 */
static void swap(chain_t *c) {
  int t = c->src;
  c->src = c->dst, c->dst = t;
}

/**
 * @brief Run one step when enabled
 *
 * @param c chain
 * @param s step
 * @param fn callback
 * @param user passed to the callback
 * @return 1 when it ran, 0 otherwise
 */
static int run_one(chain_t *c, const chain_step_t *s, chain_pass_fn fn,
                   void *user) {
  if (!s->on)
    return 0;
  fn(s->effect, c->src, c->dst, user);
  swap(c);
  return 1;
}

int chain_run(chain_t *c, chain_pass_fn fn, void *user) {
  int passes = 0;
  c->src = 0, c->dst = 1;
  for (int i = 0; i < c->count; ++i)
    passes += run_one(c, &c->steps[i], fn, user);
  return passes;
}
```

```c
// src/game.c
#include "game.h"
#include "chain.h"
#include "raylib.h"
#include <math.h>
#include <stddef.h>

// Render target size.
#define RT_W 400
#define RT_H 225
// Rotation speed in radians per second.
#define SPIN 1.0f

// Effect, invert, gray and vignette in one shader.
static const char *FRAG =
    "#version 330\n"
    "in vec2 fragTexCoord;\n"
    "in vec4 fragColor;\n"
    "out vec4 finalColor;\n"
    "uniform sampler2D texture0;\n"
    "uniform vec4 colDiffuse;\n"
    "uniform int effect;\n"
    "void main() {\n"
    "  vec4 c = texture(texture0, fragTexCoord);\n"
    "  vec3 col = c.rgb;\n"
    "  if (effect == 0) col = 1.0 - col;\n"
    "  else if (effect == 1) col = vec3(dot(col, vec3(0.299, 0.587, 0.114)));\n"
    "  else { vec2 d = fragTexCoord - 0.5;\n"
    "         col *= max(0.0, 1.0 - dot(d, d) * 2.0); }\n"
    "  finalColor = vec4(col, 1.0) * colDiffuse;\n"
    "}\n";

// The two ping-pong targets.
static RenderTexture2D target_a;
static RenderTexture2D target_b;
// Effect shader.
static Shader shader;
// Effect uniform location.
static int loc_effect;
// The chain.
static chain_t chain;
// Seconds since start.
static float t;

/**
 * @brief Target for a ping-pong index
 *
 * @param i 0 or 1
 * @return render target
 */
static RenderTexture2D target_of(int i) { return i == 0 ? target_a : target_b; }

/**
 * @brief Draw a target at 1:1, flipped
 *
 * @param from target
 * @return none
 */
static void draw_target(RenderTexture2D from) {
  Rectangle src = {0, 0, (float)RT_W, -(float)RT_H};
  Rectangle dst = {0, 0, (float)RT_W, (float)RT_H};
  DrawTexturePro(from.texture, src, dst, (Vector2){0}, 0.0f, WHITE);
}

/**
 * @brief Draw the animated scene into target 0
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  BeginTextureMode(target_a);
  ClearBackground(RAYWHITE);
  DrawRectangle(40, 40, 120, 80, SKYBLUE);
  DrawCircle((int)(200 + 80 * cosf(t)), (int)(112 + 60 * sinf(t)), 50, MAROON);
  DrawText("post fx chain", 20, 190, 20, DARKGRAY);
  EndTextureMode();
}

/**
 * @brief Draw a target through the effect shader
 *
 * @param from source target
 * @param to destination target
 * @return none
 */
static void shaded_draw(int from, int to) {
  BeginTextureMode(target_of(to));
  BeginShaderMode(shader);
  draw_target(target_of(from));
  EndShaderMode();
  EndTextureMode();
}

/**
 * @brief Run one effect pass, the chain's callback
 *
 * @param effect effect id
 * @param from source target
 * @param to destination target
 * @param user unused
 * @return none
 */
static void apply_pass(int effect, int from, int to, void *user) {
  (void)user;
  SetShaderValue(shader, loc_effect, &effect, SHADER_UNIFORM_INT);
  shaded_draw(from, to);
}

/**
 * @brief Draw the scene and run the chain
 *
 * @param none
 * @return none
 */
static void render(void) {
  draw_scene();
  chain_run(&chain, apply_pass, NULL);
}

/**
 * @brief Draw the final image stretched to the window
 *
 * @param none
 * @return none
 */
static void present(void) {
  Rectangle src = {0, 0, (float)RT_W, -(float)RT_H};
  Rectangle dst = {0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()};
  DrawTexturePro(target_of(chain.src).texture, src, dst, (Vector2){0}, 0.0f,
                 WHITE);
}

/**
 * @brief Toggle effects with 1, 2 and 3
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_ONE))
    chain_toggle(&chain, 0);
  if (IsKeyPressed(KEY_TWO))
    chain_toggle(&chain, 1);
  if (IsKeyPressed(KEY_THREE))
    chain_toggle(&chain, 2);
}

/**
 * @brief List the enabled passes and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("1 invert %s  2 gray %s  3 vignette %s",
                      chain.steps[0].on ? "on" : "off",
                      chain.steps[1].on ? "on" : "off",
                      chain.steps[2].on ? "on" : "off"),
           10, 10, 16, WHITE);
  DrawText(TextFormat("image in target %d", chain.src), 10, 30, 16, LIGHTGRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  render();
  BeginDrawing();
  ClearBackground(BLACK);
  present();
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
    t += GetFrameTime();
    update_keys();
    draw();
  }
}

/**
 * @brief Load the targets and the shader
 *
 * @param none
 * @return none
 */
static void load_resources(void) {
  target_a = LoadRenderTexture(RT_W, RT_H);
  target_b = LoadRenderTexture(RT_W, RT_H);
  shader = LoadShaderFromMemory(NULL, FRAG);
  loc_effect = GetShaderLocation(shader, "effect");
}

/**
 * @brief Build the effect chain
 *
 * @param none
 * @return none
 */
static void build_chain(void) {
  chain_init(&chain);
  chain_add(&chain, (chain_step_t){0, true});
  chain_add(&chain, (chain_step_t){1, false});
  chain_add(&chain, (chain_step_t){2, false});
}

/**
 * @brief Create the targets, shader and chain
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  load_resources();
  build_chain();
  SetTargetFPS(60);
}

/**
 * @brief Release the shader, targets and window
 *
 * @param none
 * @return none
 */
static void game_close(void) {
  UnloadShader(shader);
  UnloadRenderTexture(target_a);
  UnloadRenderTexture(target_b);
  CloseWindow();
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x53: Post FX Chain");
  game_init();
  loop();
  game_close();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x53-post-fx-chain
make run
```

Press `1`, `2`, `3` to switch effects and watch the image and the target index change. The order of the keys does not matter; the chain always runs invert, then gray, then vignette.

## Line by line

### `chain_step_t` and `chain_t`

A step is an effect id plus an enabled flag; the chain holds the steps and the two target indices. `src` always names the image.

### `chain_init`

Empty chain, image in 0, write to 1.

### `chain_add`

Capacity check and append - the bounded-list pattern.

### `chain_toggle`

Range check, flip. Toggling is the demo's only interaction.

### `swap`

Exchange the two indices. Called after every executed pass.

### `run_one`

Disabled: no callback, no swap, no count. Enabled: call with the current src/dst, swap, report one pass. The callback receives both targets, so the chain never needs to know what they are.

### `chain_run`

Image in target 0, write to target 1, then loop the steps and sum the passes. Afterwards `src` holds the final image - the caller presents it.

### `apply_pass` in the game

Sets the effect uniform, binds the destination target, binds the shader, draws the source, restores. Four lines of GPU state around one draw.

### `target_of`

Maps the chain's abstract 0/1 to the two render textures - the only place the chain meets real targets.

### `render` and `present`

Render the scene into A, run the chain, then stretch the final target to the window.

### `update_keys`

Three toggles. The HUD reads the same steps back.

## Under the hood

- **Ping-pong is mandatory.** Reading and writing the same texture in one pass is undefined; two targets alternate.
- **Parity.** The final target depends on the pass count - `src` after an even count is A, after an odd count B. Tracking it in the chain avoids assumptions.
- **Render graphs.** Modern engines declare passes and their resource dependencies, and the scheduler allocates transient targets and inserts barriers. Our chain is the tiny version.
- **Permutations vs uniform branches.** One shader with branches is simple but runs every branch's setup; separate shaders compile specialized code. At many effects, permutations win.
- **Pass merging.** Two consecutive fullscreen color ops could be one shader - fewer passes, fewer bandwidth hits. A real chain fuses where it can.
- **Bandwidth.** Each pass reads and writes a full target; at high resolution that is the cost, not the math.
- **Ordering rules.** Color grading after blur, tone mapping last, UI after everything. The list order encodes intent.
- **Transient reuse.** With two targets, 8 passes reuse the same pair - the memory cost is independent of the chain length.
- **Temporal effects.** Motion blur or temporal AA need the previous frame, a third target, and motion vectors.
- **The callback pattern.** The chain is a pure scheduler because it calls out; the same design appears in systems (`0x20`), behavior trees (`0x35`) and asset loaders (`0x21`).

## Testing

`make test` runs `tests/chain_test.c` against the real `chain.c`:

- init starts with the image in 0 and writes to 1
- steps add up to capacity
- toggling flips and rejects out-of-range indices
- running with a disabled middle pass reports two passes, calls effects 10 then 12, and passes 0->1 then 1->0
- one enabled pass leaves the image in target 1
- nothing enabled runs nothing and leaves the image in 0
- a second run reads target 0 again, even after a run with an odd number of passes

The recorded from/to values are what pin the ping-pong: a wrong swap shows up as an incorrect pair.

## Common mistakes

- **Reading and writing the same target.** Undefined results.
- **Swapping only on success.** The swap must follow every executed pass.
- **Forgetting the parity.** Presenting the wrong target shows the old image.
- **Order-dependent effects toggled in the "wrong" order and expected identical.** They compose, not commute.
- **Reallocating targets every pass.**
- **Not unsetting the shader mode.** Later draws inherit it.
- **A chain that knows about shaders.** It stops being testable.

## Checkpoint

Before moving on, check that you can say yes to each line:

- The scene stays steady with one effect on; nothing flickers.
- The HUD shows target 1 for one or three effects and target 0 for none or two.
- All three effects on gives a gray negative with dark corners.
- `make test` passes, including the two-frame test.

## Exercises

1. Add a fourth effect and a key for it.
2. Show the image after every pass in a strip of thumbnails.
3. Merge invert and gray into one shader pass and compare counts.
4. Add a per-effect intensity uniform.
5. Record the chain order in a file and reload it with `0x39`.
6. Add a pass that needs the previous frame (a simple feedback trail) with a third target.
7. Measure each pass with `0x18`.
8. Implement a render-graph-style scheduler that reuses targets by lifetime.

## Answers

1. Add a branch `effect == 3` to the shader, a `chain_add` with id 3, and a key that toggles step 3.
2. In `apply_pass`, draw the finished target into a third texture at a quarter of the size, one position further right for each pass.
3. Invert then gray is `1 - dot(col, weights)`. One pass instead of two gives the same picture and saves a full read and write of the target.
4. Add a `float amount` to the step, set it as a uniform, and end with `mix(original, col, amount)`.
5. Write one effect id per line. On reload, call `chain_init` and add the steps again.
6. Keep a third target with the last result and mix it in: `mix(new, old, 0.9)`. The circle then leaves a fading trail.
7. The CPU timer sees only the submission. Compare the total frame time with one pass and with eight, without the frame cap.
8. Note the first and last pass that uses each target. Two targets whose ranges do not overlap can share one texture.

## What you learned

- Post effects compose as an ordered chain and are toggled at run time.
- Two ping-pong targets are required because a pass cannot read and write the same texture.
- The final target depends on the parity of executed passes.
- A callback-based scheduler knows nothing about the GPU, so it can be tested.
- Disabled passes consume nothing.
- Effect order matters whenever the effects do not commute.
- One shader with an effect uniform trades specialization for simplicity.

## Next

[Lesson 0x54 - Vignette and Grain](chapter-0x54-vignette-and-grain.md): cheap filmic touches and how they combine with the chain.
