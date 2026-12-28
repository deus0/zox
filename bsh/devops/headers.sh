#!/usr/bin/env bash
# Writes each split module's _.h from its own sources (bsh/devops/header.c, split_modules in bsh/devops/objects.sh).
# Skips the work when nothing changed: obj/headers.key line 1 is the key of the sources the headers were made from,
# line 2 the hashes of the headers as written; when both match and every header is on disk there is nothing to do.
#   bash bsh/devops/headers.sh <folder>   only that module's: src/pals, gam/<game>/blocks
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.."
source bsh/devops/objects.sh
source bsh/devops/host.sh
HOST_CC=$(host_cc)
export HOST_CC   # header.c runs its preprocessor
export LC_ALL=C
# the preprocessor is told it's windows there, as the build is: its system headers aren't linux's (no poll.h)
flecs=(-Iinc/flecs/distr -include flecs.h)
! is_windows_host || flecs=(-Dzox_windows "${flecs[@]}")
bash bsh/devops/submodule.sh inc/flecs

games() { local game; for game in gam/*/_.c; do basename "${game%/_.c}"; done; }

# a game's folders, its own last: its sub modules in the order they use each other (gam/<game>/modules.h)
game_folders() {
    local module
    for module in $(game_modules "$1"); do printf 'gam/%s/%s\n' "$1" "$module"; done
    printf 'gam/%s\n' "$1"
}

# every header this script writes: one per split module, a game's and one per sub module of it, the modules' order
header_list() {
    local module game folder
    for module in $(split_modules); do printf 'src/%s/_.h\n' "$module"; done
    for game in $(games); do
        for folder in $(game_folders "$game"); do printf '%s/_.h\n' "$folder"; done
        [[ ! -f gam/$game/modules.h ]] || echo "gam/$game/modules.h"
    done
    echo src/modules.h
}

# the key of the sources: every src and gam .c file by name and content, and the scripts that make the headers
sources_key() {
    { find -L src gam -name '*.c' -type f | sort | xargs -d '\n' sha256sum
      cat bsh/devops/header.c bsh/devops/objects.sh bsh/devops/module_deps.sh bsh/devops/headers.sh
    } | sha256sum
}

# the hashes of the headers on disk, in header_list's order
own_key() { xargs -d '\n' sha256sum < <(header_list) | sha256sum; }

# one module's alone, after a build made the rest: those before it as they are on disk. A copy of one (another folder with
#  its name) too, its header beside it
if [[ -n ${1:-} ]]; then
    lower=("${flecs[@]}")
    # a game's sub modules are under it and each other
    beside=$1
    [[ $1 != gam/*/* ]] || beside=${1%/*}
    for header in $(header_list); do
        module=${header%/_.h}
        if [[ $module == "$1" || ( $module == src/* && $1 != gam/* && ${module##*/} == "${1##*/}" ) ]]; then
            exec "obj/header${host_exe}" "$1" "${lower[@]}"
        elif [[ $module == src/* || $module == "$beside"/* ]]; then
            lower+=(-include "$header")
        fi
    done
    echo "headers.sh: no module [$1]" >&2
    exit 2
fi

mkdir -p obj
key=$(sources_key)
if [[ -f obj/headers.key ]]; then
    missing=0
    while IFS= read -r header; do [[ -f $header ]] || missing=1; done < <(header_list)
    old_key= old_own=
    { read -r old_key; read -r old_own; } < obj/headers.key || true
    if [[ $missing == 0 && $old_key == "${key%% *}" && $old_own == "$(own_key)" ]]; then
        exit 0
    fi
fi

# the order first: src/modules.h and each game's, from the modules' sources
bash bsh/devops/module_deps.sh --write
for game in $(games); do bash bsh/devops/module_deps.sh --game "$game" --write; done
tool=obj/header${host_exe}
if [[ ! -x $tool || bsh/devops/header.c -nt $tool ]]; then
    "$HOST_CC" -std=gnu99 -O2 bsh/devops/header.c -o "obj/header.$$${host_exe}"
    mv "obj/header.$$${host_exe}" "$tool"
fi
# a module's macro calls are expanded with flecs' macros and the headers of the modules before it
lower=("${flecs[@]}")
for module in $(split_modules); do
    "$tool" "src/$module" "${lower[@]}"
    lower+=(-include "src/$module/_.h")
done
# each game, a module on top of them all, its sub modules between
for game in $(games); do
    above=("${lower[@]}")
    for folder in $(game_folders "$game"); do
        "$tool" "$folder" "${above[@]}"
        above+=(-include "$folder/_.h")
    done
done
# a folder whose sources are gone (a module or a game moved away) leaves its header behind, git never takes it: both go
while IFS= read -r header; do
    [[ ! -f ${header%.h}.c ]] || continue
    rm -f -- "$header"
    rmdir -- "${header%/*}" 2> /dev/null || true
done < <(find -P src gam -name _.h -type f)
# the key last, and only once every header is on disk: a temp file moved in place, so two builds in one tree are safe
{ printf '%s\n' "${key%% *}" "$(own_key)"; } > "obj/headers.key.$$"
mv "obj/headers.key.$$" obj/headers.key
