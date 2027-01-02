#!/usr/bin/env bash
# Starts a game: a project of its own beside the engine, the engine in it as a submodule, its first code a sample (doc/howto/game.md)
#   bash bsh/new.sh <name>                      ../<name>, from the sample cube
#   bash bsh/new.sh <name> --sample <sample>    from another, see: bash bsh/sample.sh list
#   bash bsh/new.sh <name> --into <folder>      made in that folder, not beside the engine
#   bash bsh/new.sh <name> --beside             kept online where this engine is: its origin is the engine's with the game's name,
#                                               and it gets the engine by ../<engine>.git, so each host uses its own
#   - nothing is committed or put online, no repo is made at a host. It stops if the folder is there already
set -euo pipefail
called_from=$PWD
cd "$(dirname "$0")/.."
source bsh/devops/host.sh
stop() { echo "!! $*" >&2; exit 1; }

name='' sample=cube into='' beside=0
while (( $# )); do
    case $1 in
        --sample|--into) (( $# > 1 )) || stop "[$1] needs a value"
            if [[ $1 == --into ]]; then into=$2; else sample=$2; fi
            shift ;;
        --beside) beside=1 ;;
        -*) stop "no option [$1], see the top of bsh/new.sh" ;;
        *) [[ -z ${name} ]] || stop "one name, not [${name}] and [$1]"
            name=$1 ;;
    esac
    shift
done
[[ -n ${name} ]] || stop "a name for it: bash bsh/new.sh <name>"
[[ ${name} =~ ^[a-z][a-z0-9_]*$ ]] || stop "[${name}]: small letters, digits and _ only, a letter first"
[[ ! -d src/${name} ]] || stop "[${name}] is a module of the engine"
! find_sample "${name}" > /dev/null || stop "[${name}] is a sample of the engine"
from=$(find_sample "${sample}") || stop "no sample [${sample}], see: bash bsh/sample.sh list"
if [[ -z ${into} ]]; then
    into=..
elif [[ ${into} != /* && ${into} != [A-Za-z]:* ]]; then
    into=${called_from}/${into}
fi
[[ -d ${into} ]] || stop "no folder [${into}]"
project=$(cd "${into}" && pwd)/${name}
[[ ! -e ${project} ]] || stop "[${project}] is there already"
url=$(git remote get-url origin) || stop "the engine has no origin to get it from"

echo "+ Making [${project}] from the sample [${sample}]"
trap 'echo "!! stopped half way, what is made so far is in [${project}]" >&2' ERR
git init --quiet -b master "${project}"
if (( beside )); then
    repo=${url##*/}
    git -C "${project}" remote add origin "${url%/*}/${name}.git"
    while read -r push; do
        [[ ${push} == "${url}" ]] && (( $(git remote get-url --push --all origin | wc -l) == 1 )) && continue
        git -C "${project}" remote set-url --add --push origin "${push%/*}/${name}.git"
    done < <(git remote get-url --push --all origin)
    url=../${repo%.git}.git
fi
git -C "${project}" submodule --quiet add -b master "${url}" zox

# the sample's own files, not the headers a build wrote there
while read -r file; do
    mkdir -p "$(dirname "${project}/src/${file#"${from}"/}")"
    cp "${file}" "${project}/src/${file#"${from}"/}"
done < <(git ls-files "${from}")
code=${project}/src/_.c
sed -i -e "1s|^// *${sample}:|// ${name}:|" \
    -e "s|bash bsh/build\.sh ${sample} .*--run|make run|" \
    -e "s|^\( *\)game_name = \"${sample}\";|&\n#ifdef zox_tests\n\1zox_tsts_${name}();\n#endif|" \
    -e "s|game_name = \"${sample}\"|game_name = \"${name}\"|" \
    -e 's|^void import_zoxgame(|#ifdef zox_tests\n#include "tst/_.c"\n#endif\n\n&|' "${code}"
grep -q "game_name = \"${name}\"" "${code}" && grep -q "zox_tsts_${name}()" "${code}" && grep -q '"tst/_.c"' "${code}" ||
    stop "the sample [${sample}] isn't written as the others are, name the game in [${code}] by hand"

mkdir -p "${project}/src/tst" "${project}/.github/workflows"
cat > "${project}/src/tst/_.c" <<END
// tst: ${name}_boot, ${name} starts and runs a second with no errors
//  - run: make test
static double zox_tst_${name}_boot_time = 0;

byte zox_tst_${name}_boot_ready(ecs* world) {
    (void) world;
    zox_tst_waiting = "a second to go by";
    if (!zox_tst_${name}_boot_time) {
        zox_tst_${name}_boot_time = zox_current_time;
    }
    return zox_current_time - zox_tst_${name}_boot_time > 1;
}

void zox_tst_${name}_boot_check(ecs* world) {
    (void) world;
    const uint errors = zox_log_errors_count - zox_tst_errors_start;
    zox_tst_check(errors == 0, "[%u] errors logged", errors);
}

void zox_tsts_${name}() {
    zox_tst_add("${name}_boot", zox_tst_${name}_boot_ready, zox_tst_${name}_boot_check, 60);
}
END

cat > "${project}/makefile" <<END
# ${name}. Its code is src/, the engine is zox/ (zox/doc/howto/game.md)
#   make run, dev, rund, gdb, package ..: any goal not here is the engine's
#   make test: its own tests
.DEFAULT_GOAL := run
.PHONY: link test

# the engine this commit is made for: brought when it isn't there, or is from before a pull. One on a branch, or further on, is being worked on
engine := \$(shell git rev-parse --verify --quiet :zox)

# src is where the engine looks for a game
link:
	@ if [ -n "\$(engine)" ] && ! { [ -e zox/.git ] && { git -C zox symbolic-ref --quiet HEAD || git -C zox merge-base --is-ancestor \$(engine) HEAD; }; } > /dev/null 2>&1; then \\
		echo "-> The engine at [\$(engine)]"; git submodule update --init zox; fi
	@ \$(MAKE) -C zox game=${name} link

test: link
	@ \$(MAKE) -C zox game=${name} test_game

# or the rule under it would make it
makefile: ;

%: link
	@ \$(MAKE) -C zox game=${name} \$@
END

cat > "${project}/.gitignore" <<'END'
# generated headers (zox/bsh/devops/headers.sh)
*.h
# pictures, sounds and other outputs to look at
/out
END

cat > "${project}/.github/workflows/build.yml" <<END
# ${name}'s builds: tested, built and released by the engine's game.yml with the engine the submodule zox points at
name: build
on:
  push:
  workflow_dispatch:
concurrency:
  group: build-\${{ github.ref }}
  cancel-in-progress: true
jobs:
  game:
    uses: deus0/zox/.github/workflows/game.yml@master
    permissions:
      contents: write
    with:
      game: ${name}
    secrets:
      keystore: \${{ secrets.ANDROID_KEYSTORE }}
      keystore_password: \${{ secrets.ANDROID_KEYSTORE_PASSWORD }}
END

cat > "${project}/readme.md" <<END
# ${name^^}

A game made with [zox](https://github.com/deus0/zox).

| Command | Does |
| :--- | :--- |
| \`make run\` | builds it and starts it |
| \`make dev\` | builds it for debugging |
| \`make test\` | runs its tests |
| \`make package\` | makes a zip in \`zox/zip/\` |

Its code is in \`src/\`, the engine in \`zox/\`. The first run gets what the engine builds with, and takes some minutes.

## License

Free and open source under the GPL, as the engine is ([license](license)).
END
cp license "${project}/license"
trap - ERR

echo "+ Made [${name}], nothing committed yet. Its code is [${code}]"
echo "  cd $(host_path "${project}") && make run"
