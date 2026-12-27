# Lesson 0x2B - Event Queue

> **Before you start:** [Lesson 0x2A - Text Input](chapter-0x2A-text-input.md)
>
> **Goal:** decouple the code that discovers something happened from the code that reacts. Producers push tagged events into a bounded ring; consumers pop and dispatch them through a handler table. Input, timers and clicks feed one queue in the demo.
>
> **Files:** [`lessons/0x2B-event-queue/`](../lessons/0x2B-event-queue/)

Controls: type or click to produce events, `Esc` exits.

By the end you will be able to explain what an event is, why a queue decouples producers and consumers, how a ring buffer stays O(1), what an overflow policy is, and how a function-pointer table dispatches by type.

## What you need

- Lesson `0x2A` finished
- `clang-format` for the format check

## What an event is

An **event** is a record that something happened, as data:

```c
typedef struct {
  event_type_t type; // What happened.
  int a, b;          // Integer payload.
  float x, y;        // Float payload.
} event_t;
```

It is not a call and not a pointer to a live object - it is a small, self-contained value. `EV_KEY` with `a = 97` (the character code of `a`), `EV_CLICK` with `x, y`, `EV_TICK` with a count.

Because it is data, it can be queued, ordered, filtered, logged, replayed, or sent over a network. A direct function call can do none of those.

## Why decouple

The direct version:

```c
if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
  spawn_bullet(GetMousePosition());   // input decides game rules
  play_sound();
  update_ui();
}
```

Input code knows the game's internals, and every new reaction edits the input code. With a queue:

```
producer (input)  ->  [ queue ]  ->  consumer (handlers)
```

The producer pushes `EV_CLICK` and knows nothing about bullets, sounds or UI. Consumers subscribe by type. Adding a reaction is a handler entry, not an edit to the producer.

It also fixes ordering and timing: events are handled one per pop, in the order they were produced, at a point in the frame you choose.

## The ring

A queue is first-in, first-out. A ring uses a fixed array:

```
head = index of the oldest
count = number stored
tail = (head + count) % MAX
```

```
after push a, b, c (head 0, count 3):
+---+---+---+---+---+---+---+---+
| a | b | c |   |   |   |   |   |
+---+---+---+---+---+---+---+---+
  ^           ^
 head        tail

after pop (head 1, count 2) and push d:
+---+---+---+---+---+---+---+---+
| a | b | c | d |   |   |   |   |
+---+---+---+---+---+---+---+---+
      ^           ^
     head        tail
```

Push writes at `tail` and counts up; pop reads at `head`, advances it, counts down. Both are O(1), no shifting, no allocation. The slot at `head - 1` is stale and ignored.

## Overflow policy

A bounded queue must decide what happens when full. Options:

- **Refuse** (`eventq_push` returns false) - lose the newest.
- **Drop the oldest** - overwrite, lose the oldest.
- **Grow** - allocate, not bounded any more.
- **Block** - wait for a consumer, only safe in threaded systems.

This lesson refuses and returns `false`, so the producer knows. Dropping the oldest is better for input where the newest matters; refusing is better when losing an event is a bug. The policy is a design decision, made explicit.

## Dispatch by type

```c
typedef void (*event_handler_t)(const event_t *e);

int eventq_dispatch(eventq_t *q, const event_handler_t *handlers) {
  event_t e;
  int n = 0;
  while (eventq_pop(q, &e))
    dispatch_one(handlers, &e), ++n;
  return n;
}
```

`handlers` is an array indexed by `event_type_t`, with `NULL` for types nobody handles. The table is the consumer registry - the same function-pointer dispatch as `0x15`'s state table and `0x20`'s systems.

Unhandled events are still consumed: the queue drains regardless. Returning the count lets the caller know how much was processed.

The handler signature takes a `const event_t *` - read-only, because the event is a temporary copy in the dispatch loop's local `e`.

## The demo

Three producers feed one queue:

- typed characters (`GetCharPressed`) -> `EV_KEY`
- left clicks -> `EV_CLICK` with the mouse position
- a half-second timer -> `EV_TICK`

Three handlers consume them, writing a description into a small history ring and remembering the last click to draw a crosshair. The HUD shows how many events remain queued (normally zero, since dispatch drains them each frame) and how many have been handled.

```
producer                 queue                handler
type "a"    -> EV_KEY 97  -> [..] -> dispatch -> on_key: "key 97"
click at 300,200 -> EV_CLICK -> ... -> on_click: crosshair moves
0.5 s elapsed -> EV_TICK 1 -> ... -> on_tick: "tick 1"
```

## New words

| Word | Meaning |
| --- | --- |
| event | a value describing something that happened |
| producer | code that creates events |
| consumer | code that reacts to events |
| queue | first-in, first-out container |
| ring buffer | fixed array with head and count |
| head / tail | oldest slot / next free slot |
| overflow policy | what to do when full |
| dispatch | route each event to its handler |
| handler | function called for one event type |
| decoupling | producers and consumers do not reference each other |
| coalescing | merging repeated events into one |
| double buffering | two queues, read the old while writing the new |

## The code

```
src/
  main.c      <- entry point
  game.c      <- producers, handlers and display
  game.h
  eventq.c    <- the ring, pop, peek and dispatch
  eventq.h
tests/
  eventq_test.c <- init, FIFO, ring head/tail, capacity, dispatch, clear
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
// src/eventq.h
#ifndef EVENTQ_H
#define EVENTQ_H

#include <stdbool.h>

// Maximum queued events.
#define EVENT_MAX 64

/**
 * @brief Kinds of event
 */
typedef enum {
  EV_NONE,  // Nothing.
  EV_KEY,   // a is the character code.
  EV_CLICK, // x and y are the click position.
  EV_TICK,  // a is the tick number.
  EV_TYPES, // Number of types.
} event_type_t;

/**
 * @brief One tagged event with a small payload
 */
typedef struct {
  event_type_t type; // Kind.
  int a, b;          // Integer payload.
  float x, y;        // Float payload.
} event_t;

/**
 * @brief A fixed ring of events
 */
typedef struct {
  event_t items[EVENT_MAX]; // Ring slots.
  int head;                 // Oldest event.
  int count;                // Stored events.
} eventq_t;

/**
 * @brief Handler called for one event type
 */
typedef void (*event_handler_t)(const event_t *e);

/**
 * @brief Empty the queue
 *
 * @param q queue
 * @return none
 */
void eventq_init(eventq_t *q);

/**
 * @brief Append an event
 *
 * @param q queue
 * @param e event
 * @return false when the queue is full
 */
bool eventq_push(eventq_t *q, event_t e);

/**
 * @brief Remove the oldest event
 *
 * @param q queue
 * @param out receives the event
 * @return false when empty
 */
bool eventq_pop(eventq_t *q, event_t *out);

/**
 * @brief Oldest event without removing it
 *
 * @param q queue
 * @return event, or NULL when empty
 */
const event_t *eventq_peek(const eventq_t *q);

/**
 * @brief Number of queued events
 *
 * @param q queue
 * @return count
 */
int eventq_count(const eventq_t *q);

/**
 * @brief Drop every event
 *
 * @param q queue
 * @return none
 */
void eventq_clear(eventq_t *q);

/**
 * @brief Pop every event and call its handler
 *
 * @param q queue
 * @param handlers one optional handler per type
 * @return number of events consumed
 */
int eventq_dispatch(eventq_t *q, const event_handler_t *handlers);

#endif // EVENTQ_H
```

```c
// src/eventq.c
#include "eventq.h"
#include <stddef.h>

void eventq_init(eventq_t *q) {
  q->head = 0;
  q->count = 0;
}

bool eventq_push(eventq_t *q, event_t e) {
  if (q->count >= EVENT_MAX)
    return false;
  q->items[(q->head + q->count) % EVENT_MAX] = e;
  ++q->count;
  return true;
}

bool eventq_pop(eventq_t *q, event_t *out) {
  if (q->count == 0)
    return false;
  *out = q->items[q->head];
  q->head = (q->head + 1) % EVENT_MAX;
  --q->count;
  return true;
}

const event_t *eventq_peek(const eventq_t *q) {
  if (q->count == 0)
    return NULL;
  return &q->items[q->head];
}

int eventq_count(const eventq_t *q) { return q->count; }

void eventq_clear(eventq_t *q) {
  q->head = 0;
  q->count = 0;
}

/**
 * @brief Call one handler when it exists
 *
 * @param handlers handler table
 * @param e event
 * @return none
 */
static void dispatch_one(const event_handler_t *handlers, const event_t *e) {
  if (e->type >= 0 && e->type < EV_TYPES && handlers[e->type])
    handlers[e->type](e);
}

int eventq_dispatch(eventq_t *q, const event_handler_t *handlers) {
  event_t e;
  int n = 0;
  while (eventq_pop(q, &e))
    dispatch_one(handlers, &e), ++n;
  return n;
}
```

```c
// src/game.c
#include "game.h"
#include "eventq.h"
#include "raylib.h"
#include <stdio.h>

// Lines of history kept.
#define LINES 10
// Seconds between generated ticks.
#define TICK_EVERY 0.5f

// Events waiting to be handled.
static eventq_t queue;
// Recent event descriptions, used as a ring.
static char lines[LINES][48];
// Descriptions written so far.
static int written;
// Seconds since the last tick.
static float tick_timer;
// Number of ticks generated.
static int tick_no;
// Last click position.
static Vector2 last_click;

/**
 * @brief Append one description to the history ring
 *
 * @param s text
 * @return none
 */
static void add_line(const char *s) {
  snprintf(lines[written % LINES], sizeof(lines[0]), "%s", s);
  ++written;
}

/**
 * @brief Handle a key event
 *
 * @param e event
 * @return none
 */
static void on_key(const event_t *e) { add_line(TextFormat("key %d", e->a)); }

/**
 * @brief Handle a click event
 *
 * @param e event
 * @return none
 */
static void on_click(const event_t *e) {
  last_click = (Vector2){e->x, e->y};
  add_line(TextFormat("click %d,%d", (int)e->x, (int)e->y));
}

/**
 * @brief Handle a tick event
 *
 * @param e event
 * @return none
 */
static void on_tick(const event_t *e) { add_line(TextFormat("tick %d", e->a)); }

// One handler per event type, NULL where none is needed.
static const event_handler_t HANDLERS[EV_TYPES] = {
    [EV_KEY] = on_key,
    [EV_CLICK] = on_click,
    [EV_TICK] = on_tick,
};

/**
 * @brief Push typed characters as key events
 *
 * @param none
 * @return none
 */
static void produce_keys(void) {
  int c;
  while ((c = GetCharPressed()) > 0)
    eventq_push(&queue, (event_t){EV_KEY, c, 0, 0, 0});
}

/**
 * @brief Push a click event when the mouse is pressed
 *
 * @param none
 * @return none
 */
static void produce_click(void) {
  if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    return;
  Vector2 m = GetMousePosition();
  eventq_push(&queue, (event_t){EV_CLICK, 0, 0, m.x, m.y});
}

/**
 * @brief Push tick events on a timer
 *
 * @param none
 * @return none
 */
static void produce_ticks(void) {
  tick_timer += GetFrameTime();
  while (tick_timer >= TICK_EVERY)
    tick_timer -= TICK_EVERY,
        eventq_push(&queue, (event_t){EV_TICK, ++tick_no, 0, 0, 0});
}

/**
 * @brief Produce this frame's events and consume them all
 *
 * @param none
 * @return none
 */
static void update(void) {
  produce_keys();
  produce_click();
  produce_ticks();
  eventq_dispatch(&queue, HANDLERS);
}

/**
 * @brief Draw the recent event descriptions
 *
 * @param none
 * @return none
 */
static void draw_lines(void) {
  int shown = written < LINES ? written : LINES;
  for (int i = 0; i < shown; ++i)
    DrawText(lines[(written - shown + i) % LINES], 40, 140 + i * 22, 18,
             DARKGRAY);
}

/**
 * @brief Draw a cross at the last click
 *
 * @param none
 * @return none
 */
static void draw_marker(void) {
  DrawCircleLines((int)last_click.x, (int)last_click.y, 12.0f, MAROON);
  DrawLine((int)last_click.x - 14, (int)last_click.y, (int)last_click.x + 14,
           (int)last_click.y, MAROON);
  DrawLine((int)last_click.x, (int)last_click.y - 14, (int)last_click.x,
           (int)last_click.y + 14, MAROON);
}

/**
 * @brief Draw the queue state, the last click and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("queue %d   events %d", eventq_count(&queue), written),
           40, 40, 16, DARKGRAY);
  draw_marker();
  DrawText("type or click to produce events   Esc: quit", 40, 400, 16, GRAY);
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
  draw_lines();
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

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x2B: Events");
  eventq_init(&queue);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
```

## Build and run

```sh
cd lessons/0x2B-event-queue
make run
```

## Line by line

### `eventq_push`

```c
if (q->count >= EVENT_MAX)
  return false;
q->items[(q->head + q->count) % EVENT_MAX] = e;
++q->count;
```

The write index is `head + count` wrapped - the tail. Count grows after the write. Refusing when full is the overflow policy.

### `eventq_pop`

Reads at `head`, advances it with wrap, shrinks the count. The slot is not cleared; count excludes it. The out-parameter returns the value because the function needs to return success separately - the same pattern as `0x22`.

### `eventq_peek`

The oldest event without removing it, or `NULL`. Useful for looking ahead.

### `eventq_clear`

Reset both fields. Old bytes remain but are unreachable.

### `dispatch_one`

Bounds-check the type *before* indexing the handler table - an event from a corrupt source must not index out of range. A `NULL` handler means "consumed, no reaction".

### `eventq_dispatch`

Drain: pop until false, dispatch each, count. The queue is empty afterwards - a frame's events are fully consumed.

### `add_line`

Writes into the history ring at `written % LINES` and increments. The display maps the ring back to chronological order with `(written - shown + i) % LINES`.

### `produce_keys`

`GetCharPressed` is a queue: drain it with `while`, pushing one event per character. It reports *characters*, not physical keys, so `a` is 97 and `A` (with Shift) is 65. `GetKeyPressed` is the other question: it answers 65 (`KEY_A`) for that key whether Shift is held or not.

### `produce_click`

`IsMouseButtonPressed` is an edge, so one event per click. The position is captured into the event payload.

### `produce_ticks`

Accumulate frame time and emit one event per elapsed interval, subtracting as it goes - the same accumulator idea as `0x0B`, for events.

### `update`

Produce everything, then dispatch everything. In a larger engine you might dispatch at a chosen point in the frame instead.

## Under the hood

- **Event flow in an engine.** OS events -> input system -> game events -> handlers -> rendering/audio. Each stage can transform or filter, and queues let stages run at different times.
- **Immediate vs deferred.** Handling an event inside the producer (a direct call) is immediate but entangles code. Queuing is deferred: decide *when* to process.
- **Double buffering.** If handlers can produce events (a click opens a menu that emits `EV_MENU_OPEN`), dispatching while pushing can loop forever or reorder. Two queues - read the old, write the new, swap - is the standard fix.
- **Coalescing.** Fifty key repeats of the same key can merge into one event with a count. It reduces queue pressure and keeps semantics.
- **Priorities.** A plain FIFO has no priority. A fixed set of queues (input before network, critical before cosmetic) or a priority field with a sorted pop adds it.
- **Timestamps.** Events often carry the time they occurred, which matters when the queue is processed later or replayed.
- **Payload ownership.** Scalar payloads are safe to copy. A pointer payload (a string, an entity) must stay valid until handled - a classic use-after-free source. Arenas (`0x0F`) or copying into the event solve it.
- **Thread safety.** A single-producer/single-consumer ring can be lock-free with atomic head/tail; multiple producers need a lock. This queue is single-threaded.
- **Memory.** `event_t` is 4 + 4 + 4 + 4 + 4 = 20 bytes (padded to 20); 64 events is 1.3 KB, plus the ring indices.
- **Replay and networking.** Recorded events can be replayed deterministically, and network messages are events with serialization.

## Testing

`make test` runs `tests/eventq_test.c` against the real `eventq.c`:

- a new queue is empty; pop fails and peek is NULL
- events come out in the order they went in
- after wrapping, the oldest event is at the head and the newest at the tail
- the queue stops at capacity
- dispatch calls handlers, drains the queue, and returns the count
- clear drops everything

The ring head/tail tests are the important ones: they catch an off-by-one in `(head + count) % MAX`.

## Common mistakes

- **Assuming unbounded growth.** The queue refuses at capacity; producers must check.
- **Pointer payloads that die.** Copy the data or keep it alive.
- **Dispatching while producing into the same queue.** Use double buffering.
- **Handler table out of bounds.** Check the type range.
- **Forgetting to drain.** The queue grows until it refuses, and old events are processed late.
- **Assuming priority from a FIFO.** There is none.
- **Clearing slots on pop.** Unnecessary work; the count already excludes them.
- **Not initializing the queue.** `head` and `count` are garbage.

## Checkpoint

Before moving on, check that you can say yes to each line:

- Type `a`: the history shows `key 97`. Type `A`: it shows `key 65`.
- Click: the cross jumps to the mouse and a `click x,y` line appears.
- A new `tick` line appears twice per second, even when you do nothing.
- The HUD shows `queue 0`, because every event is handled in the frame it was made.

## Exercises

1. Add a priority field and pop the highest priority first.
2. Add a timestamp to each event and show latency in the HUD.
3. Double-buffer the queue so handlers can push.
4. Coalesce repeated key events into one with a count.
5. Add a typed payload with a union and per-type accessors.
6. Record every event and replay them with a key.
7. Add a `EV_MOUSE_MOVE` type and throttle it.
8. Serialize events to a file with `0x17`'s format.

## Answers

1. Search the stored events for the highest priority and take the first one with it, so equal priorities keep their order. The ring no longer fits, because you take from the middle: use a plain array and close the gap.
2. Store `GetTime()` in the event when it is pushed. In the handler, now minus that time is the latency. Here it is close to 0, because events are handled in the same frame.
3. Keep two queues and an index. `dispatch` swaps the index first and then empties the old queue; whatever a handler pushes lands in the new one and is handled next frame. An event that pushes itself can then no longer loop forever.
4. Before pushing, look at the newest entry. If it has the same type and code, add 1 to its count in `b` instead of using a new slot.
5. Use `union { int key; Vector2 pos; } u;` next to the type. Write one function per type that checks the type and returns its field. Reading the wrong union member gives garbage, so the check matters.
6. Append every event with its frame number to an array. For the replay, push the ones that belong to the current frame instead of reading the keyboard. The handlers cannot tell the difference.
7. Push a move only if the mouse moved more than 4 pixels since the last one, or keep one move per frame and update it. At 1,000 reports per second a fast mouse would fill 64 slots in 0.064 seconds.
8. Write a header with a version and the count, then each field one after the other. Do not write the struct as a block: its padding and byte order belong to your compiler and machine.

## What you learned

- An event is a self-contained value describing something that happened.
- A queue decouples producers from consumers and fixes ordering and timing.
- A ring buffer gives O(1) push and pop in fixed memory, using head and count.
- Overflow policy is an explicit design choice; this queue refuses.
- A handler table indexed by event type dispatches with function pointers.
- Draining every frame keeps the queue bounded and the events timely.
- Payload ownership and reentrancy are the traps.

## Next

[Lesson 0x2C - Audio Mixer](chapter-0x2C-audio-mixer.md): channels, volume,
pan and mixing several sounds into one.
