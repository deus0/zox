#!/usr/bin/env bash
# A game's project and the engine it has as a submodule, wherever it's run from: sourced by push.sh and version.sh
stop() { echo "!! $*" >&2; exit 1; }

engine=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd -P)
game=$(git -C "$engine" rev-parse --show-superproject-working-tree)
[[ -n $game ]] || stop "[$engine] is no game's submodule, from a game's folder: bash zox/bsh/git/$(basename "$0")"
at=${engine#"$game"/}
hosts=$(git -C "$game" remote get-url --push --all origin 2> /dev/null) || stop "the game has no origin, it's pushed nowhere yet"
# its address in the game's .gitmodules: ../<repo>.git is beside the game's at each host the game is pushed to, a whole one is that repo's
module=$(git config -f "$game/.gitmodules" --get-regexp '\.path$' | sed -n "s|^submodule\.\(.*\)\.path $at\$|\1|p")
repo=$(git config -f "$game/.gitmodules" "submodule.$module.url") || stop "no address of [$at] in the game's .gitmodules"

no_changes() {
    local changes
    changes=$(git -C "$1" status --porcelain)
    [[ -z $changes ]] || stop "uncommitted changes in [$1]:"$'\n'"$changes"
}

# the engine's address at each host
engine_urls() {
    local url
    [[ $repo == ../* ]] || { echo "$repo"; return; }
    for url in $hosts; do echo "${url%/*}/${repo##*/}"; done
}

# is a commit on the engine's master there
is_pushed() {
    git -C "$engine" fetch --quiet "$1" master || stop "can't get the engine's master from [$1]"
    git -C "$engine" merge-base --is-ancestor "$2" FETCH_HEAD
}

# all of the engine's history, to tell which commits are on master
if [[ $(git -C "$engine" rev-parse --is-shallow-repository) == true ]]; then
    git -C "$engine" fetch --quiet --unshallow origin
fi
