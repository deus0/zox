# How to make a game

A game is a project of its own, a git repo with the engine (zox) inside it as a [submodule](https://git-scm.com/docs/git-submodule): the
game's code is yours, and it stays on the engine it was tested with till you move it. This page starts one from nothing.
[game_code.md](game_code.md) is what goes in the code, [zedit](https://github.com/deus0/zedit) is one to look at.

```text
<game>/
    makefile    links src/ into zox/, hands its goals to the engine's makefile
    src/        the game: _.c, and later eve/, tst/, res/, android/, icon.ico
    zox/        the engine, a submodule. bin/, zip/, tst/ and the libraries are in it
```

On Linux you need git, make, gcc, cmake and what `bash zox/bsh/deps.sh` lists (apt's names); on Windows [Git for Windows](https://git-scm.com)
and make, from PowerShell or Git Bash.

## In one go

From a checkout of the engine, [new.sh](../../bsh/new.sh) does steps 1 to 3 and writes the file of step 6, a readme and a boot test too:

```bash
bash bsh/new.sh <game>                          # beside the engine, from the sample cube
bash bsh/new.sh <game> --sample thirdperson     # from another sample
cd ../<game> && make run
```

- `--into <folder>` makes it elsewhere, `--beside` is for a game kept at the same hosts and owner as the engine (step 5's two hosts)
- It commits nothing and makes no repo online: that's step 5
- The steps by hand, and what each is for, are below

## 1. The project and the engine

```bash
mkdir <game> && cd <game>
git init -b master
git submodule add -b master https://github.com/deus0/zox.git zox
```

- The game's name is in small letters, digits and `_`, and not an engine module's (`ui`, `sky`)

## 2. The first code

Copy a [sample](../../sam/readme.md), it's a whole program:

```bash
cp -r zox/sam/rendering/cube src
```

In `src/_.c` set `game_name = "<game>"`. `src/` is a folder of its own, never the project's: it's linked into `zox/gam/`, and that link would lead
round to zox/ again.

## 3. The makefile

Name it `makefile`, with your game's name on its first line (the indents are tabs):

```make
game := <game>
.DEFAULT_GOAL := run
.PHONY: link test

# the engine this commit is made for: brought when it isn't there, or is from before a pull. One on a branch, or further on, is being worked on
engine := $(shell git rev-parse --verify --quiet :zox)

# src is where the engine looks for a game
link:
	@ if [ -n "$(engine)" ] && ! { [ -e zox/.git ] && { git -C zox symbolic-ref --quiet HEAD || git -C zox merge-base --is-ancestor $(engine) HEAD; }; } > /dev/null 2>&1; then \
		echo "-> The engine at [$(engine)]"; git submodule update --init zox; fi
	@ $(MAKE) -C zox game=$(game) link

test: link
	@ $(MAKE) -C zox game=$(game) test_game

# or the rule under it would make it
makefile: ;

%: link
	@ $(MAKE) -C zox game=$(game) $@
```

It has no shell code of its own: on Windows make starts another shell than git's, and `bash` can be WSL's. The engine's makefile picks the
right one.

And a `.gitignore` for the headers the build writes into `src/`:

```text
*.h
/out
```

## 4. Run it

| Command | Does |
|---|---|
| `make run` | builds it and starts it |
| `make dev` | builds it for debugging, with logs. `make rund` starts that one |
| `make test` | its tests, once it has some ([game_code.md](game_code.md#5-tests)) |
| `make package` | a zip to give away, in `zox/zip/` |

Any other goal is the engine's own (`zox/makefile`). The first run takes some minutes: it gets the libraries and builds the whole engine.

**Flecs and SDL** aren't yours to add: they're submodules of the engine, and the first build that needs one
fetches it, SDL compiled then. SDL is only for a build that opens a window: a headless one (`--headless`) never gets it.

## 5. Put it online

```bash
git add . && git commit -m "a new game"
gh repo create <game> --public --source . --push        # or make an empty repo on the site, then git remote add origin and git push
```

Someone else gets it with `git clone`, then `make run`: that gets the engine too.

**On two hosts**, i.e. GitHub and Codeberg, `origin` can push to both:

```bash
git remote set-url --add --push origin git@github.com:<owner>/<game>.git
git remote set-url --add --push origin git@codeberg.org:<owner>/<game>.git
```

If you keep a copy of the engine beside the game on each host, give `.gitmodules` the address `../zox.git`, so each host uses its own.

## 6. Its builds

The engine's [game.yml](../../.github/workflows/game.yml) runs its tests on each push (if its makefile has a `test` goal), builds it for Linux, Windows, Android and web, and on master replaces the
repo's nightly release. The repo needs one file, `.github/workflows/build.yml`:

```yaml
name: build
on:
  push:
  workflow_dispatch:
concurrency:
  group: build-${{ github.ref }}
  cancel-in-progress: true
jobs:
  game:
    uses: deus0/zox/.github/workflows/game.yml@master
    permissions:
      contents: write
    with:
      game: <game>
    secrets:
      keystore: ${{ secrets.ANDROID_KEYSTORE }}
      keystore_password: ${{ secrets.ANDROID_KEYSTORE_PASSWORD }}
```

- **Android** updates an app only if it's signed with the same key. Make the game's key and save it as those two secrets, once:
  `bash zox/bsh/android/keys.sh <game> --github=<owner>/<game>`. Back up both files it names. Without them each apk has a new key, and the
  old app has to be uninstalled first
- Its icons are in `src/android/res` ([android.md](android.md))
- The engine it builds with is the commit `zox` points at, from the address in `.gitmodules`: on GitHub, and pushed there

## 7. A newer engine

The game points at one commit of the engine. From the game's folder:

```bash
bash zox/bsh/git/version.sh             # which it's at
bash zox/bsh/git/version.sh master      # moved to the newest, a tag or a commit: tested, then committed
```

- It stops and says why at uncommitted changes, or an engine commit that isn't on its master online
- Tests fail with the new engine: mend the game and commit both, or go back with `git submodule update zox`
- After a `git pull` that moved the engine, the next `make` brings it. An engine on a branch, or further on than the game's commit, is left as it is

## 8. Changing the engine too

- Link the game into your own checkout of the engine: `ln -s ~/projects/<game>/src gam/<game>`. Every command there works on it, the
  open program ([tools.md](../engine/tools.md#bshreloadsh-a-program-kept-open)) and the lints too. git doesn't see the link
- An engine commit goes online before a game that points at it, `bash zox/bsh/git/push.sh` does both in that order: the engine's lint, the
  engine if it has something new, then the game. It stops at uncommitted changes or a refusal, and forces nothing
- `bsh/devops/docker.sh` can't build such a game, the link leads out of the folder it mounts
