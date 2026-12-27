# Lesson 0xFC - Appendix: lldb

> **Before you start:** [Lesson 0xFB - Appendix: Tiled](chapter-0xFB-appendix-tiled.md)
>
> **Goal:** find three planted bugs with a debugger and three checking tools, and look up the commands later. By the end you will be able to stop a program at the right moment, look into its memory, and catch the exact line that changes a value it should not touch.
>
> **Files:** [`lessons/0xFC-appendix-lldb/`](../lessons/0xFC-appendix-lldb/)

This is a reference chapter. It adds nothing to the game. Its program is called `bag`.

## What you need

- Lesson `0x05`: a first session with lldb
- Lesson `0x0F`: `malloc` and `free`
- Lesson `0x13`: asserts
- lldb, which comes with the command line tools of macOS

## New words

| Word | Meaning |
| --- | --- |
| debugger | a program that runs another one, stops it and looks inside |
| breakpoint | a place where the program stops before it goes on |
| condition | a test on a breakpoint: stop only when it is true |
| watchpoint | a stop when a piece of memory changes, no matter which line does it |
| call stack | the functions that wait for each other, the newest one first |
| sanitizer | checks that the compiler builds into a program |
| undefined behavior | something the C standard does not describe; anything may happen |
| heap | the memory from which `malloc` takes its pieces |
| memory leak | memory that is reserved and never given back |

## A bug that wounds the player

The program in `examples/bag_buggy.c` puts five items into a bag with room for four. After each one it prints the bag and the player's health:

```text
bag 1 of 4, health 100
bag 2 of 4, health 100
bag 3 of 4, health 100
bag 4 of 4, health 100
bag 5 of 4, health 5
```

Nobody attacked, and still the health falls from 100 to 5. The compiler gave no warning, with all our flags. The program did not crash. Bugs like this are found late, by a player who writes "sometimes I lose health for no reason".

Here is the data:

```c
typedef struct {
  int items[BAG_SIZE]; // Item numbers.
  int hp;              // Health of the player.
  int count;           // Items stored.
} bag_t;
```

`BAG_SIZE` is 4, and an `int` has 4 bytes. So the items are at bytes 0, 4, 8 and 12, and `hp` is at byte 16. Where would item number 5 go, `items[4]`? At 4 x 4 = 16.

You may see it already. Let us pretend we do not, and ask the debugger.

## The session

A debugger works in steps: stop somewhere, look, go on. Type `lldb build/buggy` and you get a prompt, `(lldb)`. We wrote our commands into a file so that you can repeat them exactly:

```text
# Commands for lldb; run them with make debug.
breakpoint set --name bag_add --condition 'item == 5'
run
bt
frame variable
print b->count
print *b
print sizeof(b->items) / sizeof(b->items[0])
watchpoint set variable b->hp
continue
frame select 0
print *b
watchpoint delete --force
continue
quit
```

`make debug` builds the program with `-O0 -g` and runs the file. All output below is real. We only shortened the name of the folder to three dots.

**Step 1: stop at the fifth item.** The first four are fine, so we do not want to stop there. The condition `item == 5` lets them pass.

```text
(lldb) breakpoint set --name bag_add --condition 'item == 5'
Breakpoint 1: where = buggy`bag_add + 12 at bag_buggy.c:55:24, address = 0x0000000100000558
(lldb) run
bag 1 of 4, health 100
bag 2 of 4, health 100
bag 3 of 4, health 100
bag 4 of 4, health 100
Process 56134 launched: '.../0xFC-appendix-lldb/build/buggy' (arm64)
Process 56134 stopped
* thread #1, queue = 'com.apple.main-thread', stop reason = breakpoint 1.1
       frame #0: 0x0000000100000558 buggy`bag_add(b=0x000000016fdfe4b0, item=5) at bag_buggy.c:55:24
   52  	 * @return none
   53  	 */
   54  	static void bag_add(bag_t *b, int item) {
-> 55  	  b->items[b->count] = item;
    	                       ^
   56  	  b->count = b->count + 1;
   57  	}
   58  	
Target 0: (buggy) stopped.
```

The arrow shows the line that comes next; it has not run yet. The line numbers count the license at the top of the file, too.

**Step 2: who called?** `bt` prints the call stack. `frame variable` prints the parameters.

```text
(lldb) bt
* thread #1, queue = 'com.apple.main-thread', stop reason = breakpoint 1.1
   * frame #0: 0x0000000100000558 buggy`bag_add(b=0x000000016fdfe4b0, item=5) at bag_buggy.c:55:24
     frame #1: 0x0000000100000504 buggy`main at bag_buggy.c:76:5
     frame #2: 0x0000000198774f90 dyld`start + 6652
(lldb) frame variable
(bag_t *) b = 0x000000016fdfe4b0
(int) item = 5
```

Read it from the bottom: macOS started `main`, and `main` called `bag_add` in line 76.

**Step 3: look at the numbers.** The bag holds 4 items already, and the array has room for 4. The next one goes to `items[4]`, which does not exist: the last place is `items[3]`.

```text
(lldb) print b->count
(int) 4
(lldb) print *b
(bag_t) {
  items = ([0] = 1, [1] = 2, [2] = 3, [3] = 4)
  hp = 100
  count = 4
}
(lldb) print sizeof(b->items) / sizeof(b->items[0])
(unsigned long) 4
```

**Step 4: watch the health.** Now the proof. A watchpoint stops the program when somebody writes to `hp`, wherever that is. When we set it, lldb first shows the value now, 100. Then we continue:

```text
(lldb) watchpoint set variable b->hp
Watchpoint created: Watchpoint 1: addr = 0x16fdfe4c0 size = 4 state = enabled type = m
    watchpoint spec = 'b->hp'
    watchpoint resources:
       #0: addr = 0x16fdfe4c0 size = 4
Watchpoint 1 hit:
    
new value: 100
(lldb) continue

Watchpoint 1 hit:
old value: 100
new value: 5
Process 56134 resuming
Process 56134 stopped
* thread #1, queue = 'com.apple.main-thread', stop reason = watchpoint 1
       frame #0: 0x000000010000056c buggy`bag_add(b=0x000000016fdfe4b0, item=5) at bag_buggy.c:56:14
   53  	 */
   54  	static void bag_add(bag_t *b, int item) {
   55  	  b->items[b->count] = item;
-> 56  	  b->count = b->count + 1;
    	             ^
   57  	}
   58  	
   59  	/**
Target 0: (buggy) stopped.
```

Old value 100, new value 5. The arrow points to line 56, so the line before it did the writing: `b->items[b->count] = item`. There is the bug, with file and line.

The rest of the file shows the bag once more and lets the program end. The repair is one test, "is there room?", in `src/bag.c`.

## The same bugs, found by tools

A debugger answers questions that you ask. Sanitizers ask by themselves. The program has two more bugs. Look at `bag_label` in the listing below and try to see them first.

**UndefinedBehaviorSanitizer** checks arithmetic and array places. `make ubsan`:

```text
./build/ubsan
examples/bag_buggy.c:55:3: runtime error: index 4 out of bounds for type 'int[4]'
SUMMARY: UndefinedBehaviorSanitizer: undefined-behavior examples/bag_buggy.c:55:3 
bag 1 of 4, health 100
bag 2 of 4, health 100
bag 3 of 4, health 100
bag 4 of 4, health 100
bag 5 of 4, health 5
```

One line, and the first bug is found. The message comes first because errors are written at once, while normal output waits in a buffer.

**AddressSanitizer** puts a forbidden zone around every piece of memory. `make asan`, here without the long table at the end:

```text
==56177==ERROR: AddressSanitizer: heap-buffer-overflow on address 0x602000000956 at pc 0x000104cf6af4 bp 0x00016bbaa550 sp 0x00016bba9d00
WRITE of size 7 at 0x602000000956 thread T0
    #0 0x000104cf6af0 in strcpy+0x458 (libclang_rt.asan_osx_dynamic.dylib:arm64e+0x3aaf0)
    #1 0x000104254dfc in bag_label bag_buggy.c:69
    #2 0x000104254974 in main bag_buggy.c:77
    #3 0x000198774f8c in start+0x19f8 (dyld:arm64e+0x31f8c)

0x602000000956 is located 0 bytes after 6-byte region [0x602000000950,0x602000000956)
allocated by thread T0 here:
    #0 0x000104cfd274 in malloc+0x78 (libclang_rt.asan_osx_dynamic.dylib:arm64e+0x41274)
    #1 0x000104254dec in bag_label bag_buggy.c:68
    #2 0x000104254974 in main bag_buggy.c:77
    #3 0x000198774f8c in start+0x19f8 (dyld:arm64e+0x31f8c)

SUMMARY: AddressSanitizer: heap-buffer-overflow bag_buggy.c:69 in bag_label
```

It is a different bug. The text "1 of 4" has 6 letters, and `strlen` says 6. But a text in C needs one more byte for the zero at its end. `strcpy` writes 7 bytes into 6. The report names both lines: where it was written, 69, and where the memory came from, 68.

Did it see the first bug as well? No. We repaired the label in a copy and ran it again, and AddressSanitizer said nothing. `items[4]` is outside the array but still inside the same struct, and there is no forbidden zone inside a struct. Each tool has its blind spot. Use both, as our `gate.py` does.

**leaks** looks for memory that nobody points to any more. `make leaks`, without the lines of the program itself:

```text
Process 56280 is not debuggable. Due to security restrictions, leaks can only show or save contents of readonly memory of restricted processes.

Process 56280: 192 nodes malloced for 16 KB
Process 56280: 4 leaks for 64 total leaked bytes.

STACK OF 4 INSTANCES OF 'ROOT LEAK: <malloc in bag_label>':
3   dyld                                  0x198774f90 start + 6652
2   buggy                                 0x10290c50c main + 92  bag_buggy.c:77
1   buggy                                 0x10290c5ec bag_label + 100  bag_buggy.c:68
0   libsystem_malloc.dylib                0x19a1945cc _malloc_zone_malloc_instrumented_or_legacy + 152 
====
    4 (64 bytes) << TOTAL >>
      1 (16 bytes) ROOT LEAK: <malloc in bag_label 0x7a6d024000> [16]
      1 (16 bytes) ROOT LEAK: <malloc in bag_label 0x7a6d024010> [16]
      1 (16 bytes) ROOT LEAK: <malloc in bag_label 0x7a6d024020> [16]
      1 (16 bytes) ROOT LEAK: <malloc in bag_label 0x7a6d024030> [16]
```

Every label is made with `malloc` and never given to `free`. The report says 4, but the program made 5. The address of the last label was still lying in memory when the program ended, and `leaks` counts a piece as lost only when no copy of its address is left. So the number is "at least 4". 16 bytes each, although we asked for 6: `malloc` rounds up.

The sentence "is not debuggable" is normal for a program without special rights. The counting works anyway. On macOS, AddressSanitizer does not look for leaks. When we asked for it with `detect_leaks=1`, it said "not supported on this platform".

## Command table

| Command | Short | What it does |
| --- | --- | --- |
| `breakpoint set --name bag_add` | `b bag_add` | stop at a function |
| `breakpoint set --file bag.c --line 40` | `b bag.c:40` | stop at a line |
| `run` | `r` | start the program |
| `continue` | `c` | go on to the next stop |
| `next` | `n` | run one line, calls included |
| `step` | `s` | run one line, but go into calls |
| `finish` | | run to the end of this function |
| `bt` | | show the call stack |
| `frame select 1` | `f 1` | look at the caller |
| `frame variable` | `v` | show parameters and local variables |
| `print b->count` | `p b->count` | calculate and show a value |
| `watchpoint set variable b->hp` | `w s v b->hp` | stop when it changes |
| `quit` | `q` | leave |

## The code

`src` holds the repaired program. The buggy one is in `examples`, so that the tests of this lesson can pass.

```c
// src/bag.h
#ifndef BAG_H
#define BAG_H

#include <stdbool.h>

// Most items in a bag.
#define BAG_SIZE 4

/**
 * @brief Items of a player, and the health stored right behind them
 */
typedef struct {
  int items[BAG_SIZE]; // Item numbers.
  int hp;              // Health of the player.
  int count;           // Items stored.
} bag_t;

/**
 * @brief Start with an empty bag
 *
 * @param b bag
 * @param hp health at the start
 * @return none
 */
void bag_init(bag_t *b, int hp);

/**
 * @brief Put an item into the bag
 *
 * @param b bag
 * @param item item number
 * @return false when the bag is full
 */
bool bag_add(bag_t *b, int item);

/**
 * @brief Make a label such as "4 of 4" in memory of its own
 *
 * @param b bag
 * @return text to release with free, or NULL without memory
 */
char *bag_label(const bag_t *b);

#endif // BAG_H
```

```c
// src/bag.c
#include "bag.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void bag_init(bag_t *b, int hp) {
  memset(b, 0, sizeof(*b));
  b->hp = hp;
}

bool bag_add(bag_t *b, int item) {
  if (b->count >= BAG_SIZE)
    return false;
  b->items[b->count++] = item;
  return true;
}

char *bag_label(const bag_t *b) {
  char text[32];
  snprintf(text, sizeof(text), "%d of %d", b->count, BAG_SIZE);
  char *copy = malloc(strlen(text) + 1);
  if (copy != NULL)
    strcpy(copy, text);
  return copy;
}
```

```c
// src/main.c
#include "bag.h"
#include <stdio.h>
#include <stdlib.h>

/**
 * @brief Print the label of a bag and the health behind it
 *
 * @param b bag
 * @return none
 */
static void show(const bag_t *b) {
  char *label = bag_label(b);
  printf("bag %s, health %d\n", label ? label : "?", b->hp);
  free(label);
}

int main(void) {
  bag_t bag;
  bag_init(&bag, 100);
  for (int item = 1; item <= 6; ++item)
    printf("item %d: %s\n", item, bag_add(&bag, item) ? "taken" : "bag full");
  show(&bag);
  return 0;
}
```

This is the version with the three bugs. Do not copy from it:

```c
// examples/bag_buggy.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Most items in a bag.
#define BAG_SIZE 4

/**
 * @brief Items of a player, and the health stored right behind them
 */
typedef struct {
  int items[BAG_SIZE]; // Item numbers.
  int hp;              // Health of the player.
  int count;           // Items stored.
} bag_t;

/**
 * @brief Put an item into the bag
 *
 * @param b bag
 * @param item item number
 * @return none
 */
static void bag_add(bag_t *b, int item) {
  b->items[b->count] = item;
  b->count = b->count + 1;
}

/**
 * @brief Make a label in memory of its own
 *
 * @param b bag
 * @return text to release with free
 */
static char *bag_label(const bag_t *b) {
  char text[32];
  snprintf(text, sizeof(text), "%d of %d", b->count, BAG_SIZE);
  char *copy = malloc(strlen(text));
  strcpy(copy, text);
  return copy;
}

int main(void) {
  bag_t bag = {{0}, 100, 0};
  for (int item = 1; item <= 5; ++item) {
    bag_add(&bag, item);
    printf("bag %s, health %d\n", bag_label(&bag), bag.hp);
  }
  return 0;
}
```

## Build and run

```sh
cd lessons/0xFC-appendix-lldb
make run
```

```text
item 1: taken
item 2: taken
item 3: taken
item 4: taken
item 5: bag full
item 6: bag full
bag 4 of 4, health 100
```

Then try `make debug`, `make ubsan`, `make asan` and `make leaks`. The two sanitizers end with an error on purpose or go on after it; the `Makefile` expects that.

If `make debug` does nothing for a long time, read "The debugger that waited" below.

## Line by line

### bag.c

- `bag_init` fills the whole struct with zeros and sets the health.
- `bag_add` asks first: with `count` 4 and `BAG_SIZE` 4 it returns false and writes nothing. With `count` 3 it writes to `items[3]`, the last place, and `count` becomes 4.
- `bag_label` makes the text in `text`, which has room for 32 bytes. For "4 of 4" `strlen` gives 6, and we reserve 7. The caller must give the copy to `free`.

### main.c

- `show` prints the label and frees it. When there was no memory, it prints a question mark.
- `main` offers six items. Two of them do not fit, and the program says so.

### session.lldb

- Lines with `#` are comments. The other lines are typed for you, one after the other.
- `--batch` in the `Makefile` ends lldb after the last command. `--no-lldbinit` leaves out your own settings, so that everybody sees the same.

## Under the hood

### How a breakpoint works

lldb asks macOS for permission to change the memory of the other program. Then it puts a special instruction in place of the first one of `bag_add`. When the processor reaches it, the program stops, and lldb wakes up. With a condition it stops every time as well: lldb tests `item == 5`, and if that is false it goes on at once.

### How a watchpoint works

The processor has a few places for addresses to watch. It compares every write with them while the program runs at full speed. That is why you can watch a few values, but not a hundred. `hp` was at `0x16fdfe4c0`, and the bag begins at `0x16fdfe4b0`. The difference is `0x10`, which is 16: the byte we calculated above.

### The debugger that waited

When we first ran lldb in this lesson's folder, nothing happened for more than four minutes. The folder was on the Desktop. macOS protects Desktop, Documents and Downloads: a program needs permission to read there. The program under test waited for that permission, and nobody was there to click. We copied the lesson into another folder, and the session ran at once. If yours hangs, do the same, or look for a question in System Settings under Privacy.

## Testing

`make test` prints:

```text
bag: full, label: ok
```

- **full:** four items fit and have the right numbers. The fifth is refused, and the health is still 100.
- **label:** a bag with one item says "1 of 4".

Broken on purpose, one version was caught: `>` in place of `>=` in `bag_add`, which is the bug of this lesson again. The missing byte in `bag_label` is a different matter. A normal test does not notice it, because `malloc` rounds 6 up to 16. Only AddressSanitizer does, and for that reason our gate runs every test a second time with it.

## Common mistakes

- **Debugging with `-O2`.** Lines jump and variables are missing. Build with `-O0 -g`.
- **Looking where it hurts.** The health is wrong, but the health code is fine. Ask "who writes here?", and set a watchpoint.
- **Reading the last error first.** After the first bad write everything may be wrong. Repair the first report, then run again.
- **Printing in place of asking.** `printf` is a good tool, but each new question needs a new build. In a debugger it needs one line.

## Checkpoint

You are done when

- you can say why `hp` became 5 and not another number,
- you can name one bug that AddressSanitizer finds and one that it misses,
- you can stop a program at a function, but only when a condition is true.

## Exercises

1. With which command do you stop in `bag_add` only when the bag is full?
2. Swap `hp` and `count` in the buggy struct. What would the fifth item destroy then, and where would a sixth one go?
3. Which lines of `bag_buggy.c` must change so that all three tools are silent?
4. In lldb, stop at the fifth item and type `frame select 1`. Which variables do you see now?

## Answers

1. `breakpoint set --name bag_add --condition 'b->count == 4'`.
2. `count` would be at byte 16. Writing item 5 there makes it 5, and the next line makes it 6. A sixth item would then go to `items[6]`, which is byte 24. The struct ends there, so it would hit somebody else's memory.
3. A test in `bag_add`, `+ 1` in `bag_label`, and in `main` a variable for the label that is printed and then given to `free`.
4. Those of `main`: `bag` and `item`.

## What you learned

- A condition saves you from stopping a hundred times for nothing.
- A watchpoint answers the question "who changes this?".
- UndefinedBehaviorSanitizer sees wrong places in arrays, AddressSanitizer sees wrong places in memory, `leaks` sees forgotten memory.
- A bug can sit far away from the place where you notice it.

## Next

All the new words of the book in one list: [0xFD - Appendix: Glossary](chapter-0xFD-appendix-glossary.md).
