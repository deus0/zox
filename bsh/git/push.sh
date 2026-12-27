#!/usr/bin/env bash
# Pushes the engine, then the game that points at it, to every host the game is pushed to (doc/howto/newgame.md)
#   bash zox/bsh/git/push.sh        from the game's folder
#   - stops at uncommitted changes, a lint that fails, or a host that refuses. Nothing is forced
#   - the engine's commit there already: only the game is pushed
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/shared.sh"
no_changes "$engine"
no_changes "$game"
branch=$(git -C "$engine" branch --show-current)
[[ -z $branch || $branch == master ]] || stop "the engine is on [$branch], bring it to master first"
branch=$(git -C "$game" branch --show-current)
[[ -n $branch ]] || stop "the game is on no branch"
commit=$(git -C "$engine" rev-parse HEAD)
behind=()
for url in $(engine_urls); do
    is_pushed "$url" "$commit" || behind+=("$url")
done
if (( ${#behind[@]} )); then
    (cd "$engine" && bash bsh/tst.sh lint) || stop "the engine's lint fails, nothing is pushed"
fi
for url in "${behind[@]}"; do
    git -C "$engine" push "$url" "$commit:refs/heads/master" || stop "the engine isn't at [$url], so the game isn't pushed"
done
git -C "$game" push origin "$branch"
