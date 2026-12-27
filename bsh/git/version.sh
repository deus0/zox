#!/usr/bin/env bash
# Moves a game to another engine commit: one that's at every host, tested with the game, then committed (doc/howto/newgame.md)
#   bash zox/bsh/git/version.sh                               which it's at
#   bash zox/bsh/git/version.sh <tag, commit or master>     from the game's folder
#   - tests fail: it stays there uncommitted, to mend the game or go back
set -euo pipefail

# a function, read whole before the engine's files change under it
move_version() {
    source "$(dirname "${BASH_SOURCE[0]}")/shared.sh"
    local wanted=${1:-} commit old url
    if [[ -z $wanted ]]; then
        git -C "$engine" log -1 --format='engine at %h, %cs, %s'
        return
    fi
    no_changes "$engine"
    no_changes "$game"
    old=$(git -C "$engine" rev-parse HEAD)
    for url in $(engine_urls); do
        is_pushed "$url" "$old" || stop "the engine's commit [${old:0:9}] isn't at [$url], first: bash $at/bsh/git/push.sh"
    done
    # not into the tags here: a nightly's moves
    if git -C "$engine" fetch --quiet origin "refs/tags/$wanted" 2> /dev/null; then
        commit=$(git -C "$engine" rev-parse 'FETCH_HEAD^{commit}')
    else
        git -C "$engine" fetch --quiet origin master
        [[ $wanted != master ]] || wanted=$(git -C "$engine" rev-parse --short FETCH_HEAD)
        commit=$(git -C "$engine" rev-parse --verify --quiet "$wanted^{commit}") || stop "no engine commit [$wanted] at its origin, is it pushed?"
    fi
    for url in $(engine_urls); do
        is_pushed "$url" "$commit" || stop "[$wanted] isn't on the engine's master at [$url]"
    done
    if [[ $commit == "$old" ]]; then
        echo "+ already at [$wanted]"
        return
    fi
    git -C "$engine" checkout --quiet --detach "$commit"
    git -C "$engine" submodule --quiet update       # those of its own that are here
    make -C "$game" test || stop "tests fail with [$wanted]: mend the game and commit both, or go back: git submodule update $at"
    git -C "$game" commit --quiet -m "engine at $wanted" -- "$at"
    echo "+ the game is at engine [$wanted], not pushed: bash $at/bsh/git/push.sh"
}
move_version "$@"
exit
