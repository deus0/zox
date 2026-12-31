# Modules loaded while it runs
Steps 1, 2 and 5 are done on linux x64, 3 and 6 begun, 4 and 7 a proposal. How it works: [modules.md](../engine/modules.md#loaded-again-while-it-runs).

Change a module, only it builds, and the running program takes the new one with its world still
open. The goal: every module but core (`src/_`) can be loaded again, so a change in one is tried in seconds. For desktop debug
builds only: releases, web and phones stay one program.

## Where it starts from
- A game's sub modules each have a header, a unit and an import ([modules.md](../engine/modules.md)), so one can be a library
  file (`.so`, `.dll`) of its own
- A game uses the engine and never the other way round, so taking one out leaves nothing calling into it
- Each game will be a git project of its own (2026-12-26). It keeps everything of its own in `gam/<game>/`: code, tests, res
  and docs. The engine builds whichever is there

## What can be swapped
- **What functions do** (systems, spawns, events): the old functions are made to jump to the new ones, so whatever points at
  them follows. The world goes on. Most changes are these
- **What a module holds** (a component's fields, one added or gone): flecs can't take a component out, and what is stored has
  the old shape. The world is restarted, by the program itself, back into the same save
- The loader has to tell the two apart: a hash of the module's components as its header has them

## Steps, each with its test
1. [x] One module of a game built as a library and loaded at boot in place of the linked one, the game's tests the same
2. [x] Loaded again while it runs: a test module's system adds 1, its new build adds 2, the world and its entities kept (`library_swap`)
3. [ ] Changed components
   - [x] are seen and refused (`library_refused`)
   - [ ] then the world restarted into its save
4. [ ] The build watches the sources and loads what it built, a line in the log for each (`bsh/reload.sh` does when asked)
5. [x] A test asked of the running program by name: the module loaded, its test run in a copy of the program, no boot in between
   ([reload](../engine/tools.md#bshreloadsh-a-program-kept-open))
6. [x] The engine's modules: each one is loaded alone, those that use it reach its new functions too, so no order is needed.
   Core stays: it has flecs, the world and the loader
   - [x] pals, the top one no other uses, its tests passing in the running program
   - [x] the others: every one loads, all of them in one go too (2026-12-27)
   - [x] a changed header reaches its users: `static inline` functions, `#define`s, constants (`library_inlines`)
   - [x] what a module registers, new, changed or gone (a system, its query, an observer, a test), taken without a restart (`library_registers`)
7. [ ] Later, less of a priority (2026-12-26): the editor lists the modules, with load and unload, and swaps the game it has open
8. [ ] On windows itself. Till then it's in wsl (`bsh/reload.sh --wsl`)
   - [ ] a copy of the running program: there's no fork, a test and what an import registers are each run in one. `RtlCloneUserProcess` may
     do, tried in a small program first; else a program started for each test, its boot paid every time
   - [ ] a module linked to the program's own functions and variables: a dll sees 65535 exports at most. Linked at their addresses instead
     (`ld --just-symbols`, the program at a fixed base)
   - [ ] the program's symbols from its COFF table ([symbols.c](../../src/reload/fun/symbols.c)), the jumps by `VirtualProtect`
   - [ ] the scripts without `/proc`, `setsid` and `flock` ([open_program.sh](../../bsh/devops/open_program.sh)), and its control pipe

## To watch
- A function's first bytes are written over, so the program's own code is writable for that moment: a kernel can forbid it
- `static` variables in a function start over with it, a file's go on. State belongs in components
- Windows can't overwrite a library in use: each build has its own name. Nothing is done there yet
  (a program's symbols are read another way), nor on arm (its jump is another)
- The engine's functions have to be seen by the library (`-rdynamic`, an export list on windows)
- A test on a kept world can pass on what the one before left: a full, fresh run still decides before a commit
- The lower a module, the more have its header built in
