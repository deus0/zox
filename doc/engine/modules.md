# Engine modules

A top-level module owns one build object and one public header, `<module>/_.h`, its submodules included (transforms'
header has hierarchy, layouts, transforms2 and transforms3). [Transforms source](../../src/transforms/_.c)

## Generated headers

`bash bsh/devops/headers.sh` writes every module's header; every build runs it (desktop, web, android), it takes milliseconds, and an unchanged header keeps its timestamp. Headers are
not in git: edit the module's sources. [Header generator](../../bsh/devops/header.c)

The generator reads the module's `_.c` and the files it includes from inside the module, nothing else, and keeps:

| In the source | In the header |
|---|---|
| `#define`, `#if`.. `#endif`, `#include <system>` | as they are, so one header fits every build config |
| `typedef`, `struct`, `enum` | as they are |
| `static inline` functions, `static const` values | as they are |
| a function | its prototype |
| a global (`__thread` too) | an `extern`, its initializer taken out |
| a `static` function or variable | left out: private to the module (a `static` function the header calls is kept, `static inline`) |
| a macro call at the top (`zoxc_byte(Foo);`) | expanded (flecs' macros and the lower modules' headers), then by these rules, under a `// zoxc_byte(Foo);` line |

A module's sources need nothing for their header. A header has no `#include` of project files: whoever includes it
includes the lower modules' headers first (main.c: `defines.c`, `includes.c`, `_/_.h`, then the modules).

## Module objects

Every module compiles on its own: core, then the modules in the order they use each other (`src/modules.h`, written every
build by `module_deps.sh --write` from the scanner's inferred dependencies; `split_modules` in
[objects.sh](../../bsh/devops/objects.sh)). The build writes each one's unit (`obj/<key>/units/maths.c`): `defines.c`,
`includes.c`, core's header, the headers of the modules before it, then its `_.c`; the
module's own files stay as they are. `main.c` and a module build's universe include only headers. A target links the
modules its units include the headers of (their `.d` files). Module objects are shared by every target with the same
flags (`obj/<key>/`); a target's own unit and link sit in `obj/<key>/<target>/`, and so does a module that reads
`zox_module_universe` or `zox_game`.
Each build marks its cache as used, then clears what's left behind here (`bash bsh/devops/clear_cache.sh --list` shows what
would go): caches and test programs (`tst/bin/tst_<name>/`) no build used for a day, and tests' pictures, sounds, logs and raw
data older than 3 days in `tst/`. What's worth keeping goes in `out/`, which it never touches.

What a module shares has to be public: a `static` function or variable another module uses isn't `static`, and a
`static inline` function using the module's `static` state stays private to it.

Run `bash bsh/tools/test_headers.sh` to check the generator on a probe module: what its header keeps and leaves out,
and a second unit linking against it.

## Loaded again while it runs
A debug program on linux x64 built with `bash bsh/build.sh <game> --reload` takes a module's new build in with its world
open ([the tool](tools.md#bshreloadsh-a-program-kept-open), [plan](../plans/dynamic_modules.md)). Its objects are any
other build's, only linked so libraries find its functions. Without the flag nothing changes.

1. `bash bsh/devops/library.sh <program's folder> pals` builds that one module's header and unit, with the program's flags, into
   a library with a name of its own. More than one changed are built together and taken in together
2. `spawn_library(world, path)` ([reload](../../src/reload/_.c)) has it opened between two frames, on the main thread. Its entity
   holds its handle and it stays open
3. Each function the program has of that module, static ones too, is made to jump to the new one of its name: its first bytes
   are written over. So systems, observers, hooks, tests, function pointers and calls from other modules all run the new code.
4. What it registers is read by running its import, the last build's and the new one's, each in a copy of the program (a fork)
   where flecs' own functions jump to ones that write it down ([registers.c](../../src/reload/fun/registers.c)). The program
   itself is given what differs, so a spawn or a setting in an import doesn't happen twice and no module does anything for it

What the new build takes, and what it doesn't:

| Changed | |
|---|---|
| a function, a `#define`, a `const` value | the new one |
| a variable's first value | the program's goes on as it is, static or shared. A static one in a function starts over |
| a component: a field, one added or gone | refused with an error line, the old build goes on (a hash of them as the header has them) |
| a test, a system, an observer: a new one, one gone, a timeout, a query, a phase | as the new one has it. A new system is the last in its phase till a restart |
| what else an import does: a prefab, a launch argument, a module in it | a warning: as it was till a restart |
| a `static inline` function other modules use | the new one everywhere: each unit's copy is a real function in a debug build, made to jump to it ([inlines.c](../../src/reload/fun/inlines.c)) |
| a `#define`, a constant or what a function takes, that other modules use | the modules that mention it are built and taken in with it, found by name ([header_changes.c](../../bsh/devops/header_changes.c)) |
| one of those that a struct or a shared array is made with, or that core's files use | refused: it needs a restart |

Core (`src/_`) can't be loaded again.

## Verify a module change

Keep engine compilation in the existing Bash build and let the compiler report dependencies. When changing the build,
count both the tools a contributor must install and the project-specific code they must maintain. Header generation
needs a C compiler, nothing else.

Start with [an isolated build and suite](../patterns/modules.md#check-the-boundary). Each module defines
its own component IDs. Other modules see them through generated declarations. Dependency files track
included source and header changes. See [object compilation](../../bsh/devops/objects.sh).

Run `bash bsh/build.sh <game> --opengl --logs --check-modules` to compile each module entry point independently with the
selected target flags (the units the build writes). Each failure reports its first
compiler error and the command exits unsuccessfully if any module fails. Linking and incremental rebuild behavior
are separate checks.

A new module needs nothing listed: a folder with a `_.c` and its import, the build orders and compiles it.

## Games
A game (`gam/<game>`) is a module on top: its header `gam/<game>/_.h` is generated too, and its unit (`game.c`: every
module's header, then its `_.c`) compiles in the target's folder; `main.c` includes its header (`zox_nexus_game`). A game
uses the engine, the engine never uses a game.

A game's own folder is a sub module when its `_.c` has an import (`gam/<game>/blocks/_.c`, `import_zoxel_blocks`, named for
the game first: the engine has a `blocks`). Without one it's just a folder its game includes, all a small game needs. Each has:
- its own generated header, and its own unit (`game_blocks.c`) that sees the engine's headers and those of the sub modules
  before it, so one changed builds alone
- a place in `gam/<game>/modules.h` (generated), the order they use each other: two using each other stop the build, as the
  engine's do (`module_deps.sh --game zoxel --module blocks` shows who uses it)
- its tests in its `tst/`: `bash bsh/tst.sh all --module zoxel/blocks` runs them, in the game

A sub module's folder can be a link to another game's (a git submodule of the game): its parts used as they are, never copied. They keep
their names, and find their files in the using game's own `res/`, so that's a link too.

The game's import calls the sub modules' (`zox_add_module(zoxel)`), and its `_.c`, on top, uses them all: settings, menus,
and the tests that play it. The engine's own sub modules (`physics/physics3`) have no header or unit of their own yet, their
module's has them.
