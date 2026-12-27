#!/usr/bin/env bash
# One of the engine's submodules at its commit, fetched by the build that needs it, so there's no step to remember:
#   bash bsh/devops/submodule.sh inc/flecs    flecs, every build (our fork, doc/engine/flecs_patches.md)
#   bash bsh/devops/submodule.sh ext/sdl3     SDL, only a build with its window (update = none in .gitmodules)
#  - there already: nothing to do. On a branch: it's being worked on, left as it is
#  - what a build downloaded there before they were submodules is moved to <path>_old, to be deleted by hand
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.."
export GIT_TERMINAL_PROMPT=0      # they are public: an address that is none fails, it never asks for a login
path=${1:?which submodule}
git() { command git -c 'safe.directory=*' "$@"; }      # in a container the checkout is another user's

if ! wanted=$(git rev-parse --verify --quiet ":$path"); then
    [[ -z $(ls -A "$path" 2> /dev/null) ]] || exit 0      # no git here (a container's mount), but the files are
    echo "!! [$path] is a submodule, and this folder no git clone: git clone https://github.com/deus0/zoxel.git"
    exit 1
fi
if [[ -e $path/.git ]]; then
    [[ $(git -C "$path" rev-parse HEAD) != "$wanted" ]] || exit 0
    if branch=$(git -C "$path" symbolic-ref --quiet --short HEAD); then
        echo "- [$path] is on its branch [$branch], left as it is"
        exit 0
    fi
elif [[ -L $path ]]; then
    rm -- "$path"       # a link to another worktree's
elif [[ -n $(ls -A "$path" 2> /dev/null) ]]; then
    [[ ! -e ${path}_old ]] || { echo "!! [$path] and [${path}_old] are both in the way, delete one"; exit 1; }
    mv -- "$path" "${path}_old"
    echo "- [$path] was a download, now [${path}_old], it can be deleted"
fi
echo "-> Fetching [$path] at [${wanted::9}]"
update() { git "$@" submodule --quiet update --init --checkout --depth 1 -- "$path"; }
update || {
    # a fork of the engine has no flecs beside it
    [[ $path == inc/flecs ]] || exit 1
    update -c submodule.flecs.url=https://github.com/deus0/flecs.git || update -c submodule.flecs.url=https://codeberg.org/deus/flecs.git
}
