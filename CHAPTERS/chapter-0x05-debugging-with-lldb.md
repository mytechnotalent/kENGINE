# Lesson 0x05 - Debugging with lldb

> **Before you start:** [Lesson 0x04 - Modules and the Build](chapter-0x04-modules-and-the-build.md)
>
> **Goal:** learn to catch a crash, find out where it happened, inspect the program's memory, and fix the bug - then step through working code to watch it think.
>
> **Files:** [`lessons/0x05-debugging-with-lldb/`](../lessons/0x05-debugging-with-lldb/)

By the end you will be able to explain what a debugger does, what debug
information is, what a call stack and a frame are, how a pointer can be `NULL`,
what a memory fault looks like on macOS, and how to drive `lldb` with
breakpoints, stepping and expression printing.

## What you need

- Lesson `0x04` finished
- The Xcode Command Line Tools, which include `lldb`

Check:

```sh
lldb --version
```

## What a debugger is

A debugger is a program that runs another program under its control. It can
pause that program at chosen moments, show the values living in memory, run one
line at a time, and continue. Think of a microscope pointed at a running process
instead of a slide.

Without a debugger, a crash gives you one line from the shell:

```
Segmentation fault: 11
```

That tells you a crash happened, not where or why. A debugger freezes the instant
of the crash and lets you look around: which function, which line, which values,
which memory address.

The compiler cooperates by writing **debug information** next to the executable:
a map from machine-code addresses to source lines, function names and variable
locations. That map is what lets `lldb` say `m = NULL` instead of showing a raw
stack address. Without it you can still see addresses and disassembly, but not
source lines or names.

The flag that produces it is `-g`. This lesson's Makefile also uses `-O0` (no
optimization): optimized code is rearranged, inlined and reordered, so the line
the debugger shows can jump around and variables can vanish. For debugging,
`-O0 -g` is the honest view of your source.

## New words

| Word | Meaning |
| --- | --- |
| debugger | a program that controls another program to inspect it |
| debug information | the address-to-source map written by `-g` |
| breakpoint | a marker that stops the program when execution reaches it |
| frame | one function call on the stack, with its locals and return address |
| call stack | the chain of frames, innermost first |
| backtrace | a printed view of the call stack |
| step over (`next`) | run the current line; run any call it makes whole |
| step into (`step`) | run the current line; enter a function it calls |
| finish | run until the current function returns |
| continue | resume until the next breakpoint or crash |
| watchpoint | stop whenever a chosen memory location changes |
| dereference | read or write memory through a pointer: `*p`, `p->field` |
| `NULL` | the pointer value zero, pointing at nothing |
| register | a small, fast storage slot inside the CPU |
| disassembly | machine instructions shown as text |
| signal / exception | the operating system's way of reporting a fault |
| `EXC_BAD_ACCESS` | macOS's fault for touching invalid memory |
| process | a running program with its own memory |
| thread | one stream of execution inside a process |

## The code

```
src/
  main.c        <- entry point
  debug.c       <- monster lookup and damage
  debug.h
examples/
  debug_buggy.c <- deliberately broken version for the crash session
tests/
  mobj_test.c   <- lookup and damage behavior
```

```c
// src/main.c
#include "debug.h"

int main(void) { return debug_run(); }
```

```c
// src/debug.h
#ifndef DEBUG_H
#define DEBUG_H

#include <stdbool.h>

// Number of monsters in the demo.
#define NUM_MONSTERS 4

/**
 * @brief One monster
 */
typedef struct {
  int id; // Entity id.
  int hp; // Health points.
} mobj_t;

/**
 * @brief Find a monster by id
 *
 * @param id entity id
 * @return monster, or NULL when it does not exist
 */
mobj_t *mobj_find(int id);

/**
 * @brief Damage a monster
 *
 * @param id entity id
 * @param amount damage
 * @return true when the monster exists
 */
bool mobj_damage(int id, int amount);

/**
 * @brief Run the demo
 *
 * @param none
 * @return 0 on success
 */
int debug_run(void);

#endif // DEBUG_H
```

```c
// src/debug.c
#include "debug.h"
#include <stdio.h>

// Monsters used by the demo.
static mobj_t monsters[NUM_MONSTERS] = {
    {1, 100},
    {2, 50},
    {3, 25},
    {4, 10},
};

mobj_t *mobj_find(int id) {
  for (int i = 0; i < NUM_MONSTERS; ++i)
    if (monsters[i].id == id)
      return &monsters[i];
  return NULL;
}

bool mobj_damage(int id, int amount) {
  mobj_t *m = mobj_find(id);
  if (m == NULL)
    return false;
  m->hp -= amount;
  return true;
}

int debug_run(void) {
  mobj_t *m = mobj_find(2);
  printf("monster 2 starts with %d hp\n", m->hp);
  printf("damage 2: %d\n", mobj_damage(2, 10));
  printf("damage 99: %d\n", mobj_damage(99, 10));
  printf("monster 2 ends with %d hp\n", mobj_find(2)->hp);
  return 0;
}
```

## Build and run

```sh
cd lessons/0x05-debugging-with-lldb
make run
```

```
monster 2 starts with 50 hp
damage 2: 1
damage 99: 0
monster 2 ends with 40 hp
```

Monster 99 does not exist, so `mobj_damage(99, 10)` reports failure (`0`) and the
program survives.

## Reproducing a crash

The file `examples/debug_buggy.c` is the same program with one line missing:

```c
// The deliberate bug: no NULL check on the result of mobj_find.
bool mobj_damage(int id, int amount) {
  mobj_t *m = mobj_find(id);
  m->hp -= amount;
  return true;
}
```

Build it separately so the good binary stays intact, then run it under `lldb`:

```sh
clang -std=c11 -O0 -g -Isrc examples/debug_buggy.c src/main.c -o /tmp/debug_buggy
lldb /tmp/debug_buggy
```

A session, with addresses shortened to `0xADDR` (they differ per build):

```
(lldb) run
monster 2 starts with 50 hp
damage 2: 1
Process 16688 stopped
* thread #1, queue = 'com.apple.main-thread', stop reason = EXC_BAD_ACCESS (code=1, address=0x4)
    frame #0: 0xADDR debug_buggy`mobj_damage(id=99, amount=10) at debug_buggy.c:51:9
   48  	// The deliberate bug: no NULL check on the result of mobj_find.
   49  	bool mobj_damage(int id, int amount) {
   50  	  mobj_t *m = mobj_find(id);
-> 51  	  m->hp -= amount;
    	        ^
   52  	  return true;
   53  	}
Target 0: (debug_buggy) stopped.
(lldb) bt
* thread #1, queue = 'com.apple.main-thread', stop reason = EXC_BAD_ACCESS (code=1, address=0x4)
   * frame #0: 0xADDR debug_buggy`mobj_damage(id=99, amount=10) at debug_buggy.c:51:9
     frame #1: 0xADDR debug_buggy`debug_run at debug_buggy.c:59:29
     frame #2: 0xADDR debug_buggy`main at main.c:32:25
     frame #3: 0xADDR dyld`start + 6652
(lldb) frame select 0
(lldb) frame variable
(int) id = 99
(int) amount = 10
(mobj_t *) m = NULL
(lldb) p m
(mobj_t *) NULL
(lldb) quit
```

Read it line by line:

- **`run`** starts the program. It prints two lines, then faults.
- **`EXC_BAD_ACCESS (code=1, address=0x4)`**: the process tried to touch memory it may not touch. The address is `0x4`: the pointer is `NULL`, address 0, and `hp` sits 4 bytes into the struct, so `m->hp` lives at 0 + 4 = 4. A tiny address like this is the fingerprint of a `NULL` struct pointer. `code=1` is the Mach kernel's "invalid address" reason.
- **`thread #1, queue = 'com.apple.main-thread`**: the fault is on the main thread - the only thread this program has.
- **`frame #0 ... mobj_damage(id=99, amount=10) at debug_buggy.c:51:9`**: the innermost call is `mobj_damage`, called with `id = 99`, `amount = 10`, on line 51, column 9. The arguments are shown because debug information describes them.
- **The source listing** shows lines 48-53. `->` marks the exact line, and `^` points into it.
- **`bt`** prints the backtrace: frame 0 is `mobj_damage`, frame 1 is `debug_run` (which called it), frame 2 is `main` (which called `debug_run`), frame 3 is `dyld`'s `start` (which started the process). That chain is the **call stack**.
- **`frame select 0`** chooses the innermost frame (already selected here) - useful after walking up.
- **`frame variable`** prints the arguments and locals of that frame: `id`, `amount` and `m`.
- **`m = NULL`** is the answer. `mobj_find(99)` found no monster and returned `NULL`, and `m->hp` then followed a pointer to address 0, plus 4 bytes to reach `hp`.
- **`p m`** evaluates the expression and prints it. `p m->hp` would try to read address 4 and fail the same way.

Why address 0 is special: the operating system never maps usable memory at address zero or in the pages right after it, so address 4 is off limits too. A dereference of `NULL` therefore always faults instead of silently reading garbage. That is the one good thing about this bug.

### The C in this lesson

Everything here uses ideas from earlier lessons; here is how they fit together.

```c
typedef struct {
  int id; // Entity id.
  int hp; // Health points.
} mobj_t;
```

A struct with two `int` members. Each `int` is 4 bytes on this platform, so one
`mobj_t` is 8 bytes: `id` at offset 0, `hp` at offset 4.

```c
static mobj_t monsters[NUM_MONSTERS] = {
    {1, 100},
    ...
};
```

An **array** of four structs. `static` gives it internal linkage (private to
`debug.c`), and the initializer fills it at load time. It occupies 4 * 8 = 32
bytes, in `__DATA` because it has nonzero initial values.

```c
mobj_t *mobj_find(int id) {
  for (int i = 0; i < NUM_MONSTERS; ++i)
    if (monsters[i].id == id)
      return &monsters[i];
  return NULL;
}
```

The return type is a **pointer**: `mobj_t *` holds the address of a monster.
`&monsters[i]` produces that address. If the loop finishes without a match, the
function returns `NULL` - address zero - meaning "no monster". Every caller must
check for it.

```c
mobj_t *m = mobj_find(id);
m->hp -= amount;
```

`m` receives either a real address or `NULL`. `m->hp` is `(*m).hp`: follow the
pointer, take the `hp` member. Following a `NULL` pointer is the bug.

`printf("damage 2: %d\n", ...)` prints an `int` where `%d` sits. `%s` prints a
string and `%p` prints a pointer - useful when asking a debugger for addresses.

## The crash in slow motion

At the moment of the fault, the process has one stack holding four frames:

```
higher addresses
+-----------------------------+
| dyld start                  |  frame #3  (system startup)
+-----------------------------+
| main's frame                |  frame #2
|   return address into dyld  |
+-----------------------------+
| debug_run's frame           |  frame #1
|   return address into main  |
|   m = ...                   |
+-----------------------------+
| mobj_damage's frame         |  frame #0  <- the CPU is here
|   id = 99                   |
|   amount = 10               |
|   m = NULL                  |
|   return address into       |
|   debug_run                 |
+-----------------------------+
lower addresses
```

Each frame holds that call's arguments, its local variables and where to return
when it finishes. `bt` prints them from the innermost outward.

What happens, in order:

1. `debug_run` calls `mobj_damage(99, 10)`.
2. `mobj_damage` calls `mobj_find(99)`.
3. `mobj_find` compares 99 with ids 1, 2, 3 and 4. None match.
4. It returns `NULL`, so `m` becomes address zero.
5. `m->hp` asks the CPU to read memory at address 4: 0 from `m`, plus 4 for the offset of `hp`.
6. The memory unit finds no mapped page there. The CPU raises a fault, the Mach kernel turns it into `EXC_BAD_ACCESS`, and lldb stops the process before the instruction can complete.
7. The debugger now shows frame 0, where `m` is `NULL`.

The fix is step 4.5: check `m` before step 5.

## The fix

Check the pointer before using it:

```c
bool mobj_damage(int id, int amount) {
  mobj_t *m = mobj_find(id);
  if (m == NULL)
    return false;
  m->hp -= amount;
  return true;
}
```

That is the version in `src/debug.c`: if the monster does not exist, report failure and touch nothing.

## Stepping through working code

A debugger is not only for crashes. Set a breakpoint on the function and watch a
call happen:

```
(lldb) breakpoint set -n mobj_damage
Breakpoint 1: where = debug`mobj_damage + 20 at debug.c:49:25, address = 0xADDR
(lldb) run
monster 2 starts with 50 hp
Process 16700 stopped
* thread #1, queue = 'com.apple.main-thread', stop reason = breakpoint 1.1
    frame #0: 0xADDR debug`mobj_damage(id=2, amount=10) at debug.c:49:25
-> 49  	  mobj_t *m = mobj_find(id);
(lldb) frame variable
(int) id = 2
(int) amount = 10
(mobj_t *) m = 0xADDR
(lldb) p id
(int) 2
(lldb) next
[... stops at line 50, after the assignment ...]
(lldb) p m
(mobj_t *) 0xADDR
(lldb) p m->hp
(int) 50
(lldb) next
[... stops at line 52, the if was false ...]
(lldb) p m->hp
(int) 50
(lldb) continue
damage 2: 1
[... hits the breakpoint again, this time id = 99 ...]
(lldb) next
[... stops at line 50 ...]
(lldb) p m == NULL
(bool) true
(lldb) continue
damage 99: 0
monster 2 ends with 40 hp
Process 16700 exited with status = 0
```

Things to notice:

- At the first stop, `m` already shows a number - but line 49 has not run yet, so
  that is leftover stack garbage from an earlier call. Never trust a local before
  the line that assigns it.
- `next` runs one source line and stops. After it, `m` is real and `m->hp` is 50.
- `p m->hp` after the second `next` still prints 50 because line 52 has not
  executed yet - the debugger stops *before* the line.
- The second call has `id = 99`; after `next`, `m` is `NULL` and `m == NULL` is
  `true`, so the `if` returns `false` and there is no crash.

`step` instead of `next` would enter `mobj_find` and let you walk inside it.
`finish` runs until the current function returns to its caller.

## Command cheat sheet

| Command | Short form | Does |
| --- | --- | --- |
| `breakpoint set -n name` | `b name` | break at a function |
| `breakpoint set -f file -l n` | | break at a file and line |
| `run` | `r` | start the program |
| `next` | `n` | step over one line |
| `step` | `s` | step into a call |
| `finish` | | run to the end of this function |
| `continue` | `c` | resume |
| `backtrace` | `bt` | show the call stack |
| `frame select n` | `f n` | choose a stack frame |
| `frame variable` | `fr v` | show locals and arguments |
| `p expr` | | evaluate and print |
| `watchpoint set variable v` | | stop when `v` changes |
| `disassemble` | `di` | show machine code |
| `register read` | `reg r` | show CPU registers |
| `quit` | `q` | leave |

## Under the hood

- **Debug information** is data in a format called DWARF. On macOS it stays in the
  object files, or in a separate `debug.dSYM` folder that `clang` writes beside
  the program when it compiles and links in one command, as our Makefile does.
  On Linux it sits inside the executable. It records, for each machine instruction, the source line and column,
  and for each variable its register or stack offset. `-g` writes it; `-O0` makes
  it accurate.
- **A frame** is an *activation record*: the return address, saved registers,
  arguments and locals of one call. On arm64 the stack grows downward, and each frame occupies a chunk of it. `bt` walks from frame to frame using unwind
  information or the frame-pointer chain (`x29` on arm64).
- **`EXC_BAD_ACCESS`** is a Mach exception, not a Unix signal. The kernel raises
  it when a page is unmapped or protected; `address=0x4` lies in the first
  page of memory, which is never mapped. lldb catches it and stops the process.
- **Registers at the crash.** On arm64 the first arguments arrive in `x0`,
  `x1`, ... At the faulting line, `m` was loaded into a register and used as a
  base address. `register read x0` (or `reg read`) shows what the CPU was
  holding; `disassemble` shows the instruction that faulted, often a load
  (`ldr`) with the NULL base.
- **`p` is not magic.** It evaluates an expression in the paused process using
  the debug information to find variables, then reads memory through the same
  interfaces the debugger uses to control the process.
- **Why `dyld` appears** at the bottom of `bt`: the system loader called the C
  runtime startup code, which called `main`. The stack ends in system frames.
- **Process control** on macOS uses the Mach task and thread APIs, the same
  foundation `ptrace`-style debugging sits on. lldb is an LLVM project, which is
  why its command syntax feels different from gdb's.

## Testing

`make test` runs `tests/mobj_test.c`. Among other cases, it damages an unknown
id and asserts the result is `false` - the exact scenario that crashed the buggy
version. A regression test turns a fixed bug into a bug that cannot come back
unnoticed.

## Experiments and common mistakes

- **Debugging an optimized build.** Variables show `<optimized out>` and the
  current line jumps. Rebuild with `-O0 -g`.
- **Forgetting `-g`.** You still get function names from the symbol table, but no
  source lines or variable names.
- **Setting a breakpoint on a line that never executes.** Check the control
  flow first.
- **Confusing `next` and `step`.** `next` runs the whole call; `step` enters it.
- **Reading a local before its assignment.** It contains garbage - as `m` did at
  the first stop.
- **Looking only at frame 0.** The cause may be a wrong argument passed from
  frame 1; walk up with `frame select` and `frame variable`.
- **Trusting `continue` after a crash.** A faulted process cannot continue
  usefully; fix, rebuild, rerun.

## Checkpoint

Before moving on, check that you can say yes to each line:

- `make run` prints four lines and ends with `monster 2 ends with 40 hp`.
- The broken example stops in lldb with `EXC_BAD_ACCESS (code=1, address=0x4)`.
- `bt` lists `mobj_damage`, `debug_run`, `main` and `start` in that order.
- `frame variable` shows `m = NULL`.

## Exercises

1. Rebuild `examples/debug_buggy.c` and confirm the test would crash against it
   by replacing `src/debug.c` in a scratch copy.
2. Break on `debug_run` and print `monsters[0]`. Why is a `static` array visible
   here?
3. Break on `debug_run`, run, then `watchpoint set variable monsters[1].hp` and
   continue. Which line changes it, and why index 1 for monster 2?
4. At the crash, run `register read x0`. Which register holds the NULL pointer?
5. At the crash, run `disassemble` and identify the faulting instruction.
6. Reproduce the whole crash session without the interactive prompt:
   `lldb -b -s cmds.txt /tmp/debug_buggy`.
7. Break on `mobj_find`, call it with `p mobj_find(99)`, and inspect the result.
8. Set a conditional breakpoint, for example `breakpoint set -n mobj_damage -c 'id == 99'`, and explain when it stops.

## Answers

1. The test asks for monster 99 and expects `false`. The broken version crashes there, so `make test` fails.
2. It prints `(mobj_t)  (id = 1, hp = 100)`. `static` hides a name from other source files, not from the debugger: the debug information lists it and it has a fixed address.
3. It stops at `m->hp -= amount` in `mobj_damage`. Monster 2 is the second element, and indices start at 0, so it is `monsters[1]`.
4. `x0` is 0, but so are other registers. The one that matters is the one in the faulting instruction, which the next answer finds.
5. lldb marks it with `->`. In our build it was `ldr w8, [x9, #0x4]`: load 4 bytes from the address in `x9` plus 4. `x9` was 0, so the address was 4. Your compiler may choose another register.
6. Put `run`, `bt`, `frame variable` and `quit` in `cmds.txt`, one per line. `-b` means batch and `-s` reads the file.
7. It prints `(mobj_t *) NULL`: the lookup itself is correct, and only the caller forgot to check it.
8. The first call has `id = 2` and runs through. The second has `id = 99`, so lldb stops there, before the bad line.

## What you learned

- A debugger pauses, inspects, steps and resumes another process.
- `-g` writes the map from machine code to source; `-O0` keeps it honest.
- A frame is one call; the backtrace is the chain of frames.
- `NULL` is address 0, and dereferencing it faults with `EXC_BAD_ACCESS`.
- `frame variable` and `p` read the paused program's memory using debug information.
- `next` vs `step`, breakpoints, continue and watchpoints are the core toolkit.
- A crash is a question: where, with what values, and why.

## Next

[Lesson 0x06 - Text and Fonts](chapter-0x06-text-and-fonts.md): bitmap fonts,
measuring text, and drawing strings we control.
