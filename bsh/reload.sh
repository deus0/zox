#!/usr/bin/env bash
# The headless program kept open here takes in whatever changed, only those modules built. None open: it's built and started
#   bash bsh/reload.sh                 what changed since it was built or last loaded. Exit 0 if the program has it all
#   bash bsh/reload.sh --restart       built and started again: core, a component, whatever can't be taken in
#   bash bsh/reload.sh --stop             every one open here, or --game's
#   bash bsh/reload.sh --game <name>   with any of those: this game's (bsh/shared/game.sh's), each has its own
#   bash bsh/reload.sh --wsl           on windows: with any of those, in wsl (bsh/devops/wsl.sh). Not yet without
#   then bash bsh/tst.sh <test> runs in it. How: doc/engine/modules.md
set -euo pipefail
cd "$(dirname "$0")/.."
source bsh/devops/host.sh
if [[ ${host_os} == windows ]]; then
    if [[ " $* " != *" --wsl "* ]]; then
        echo "!! todo: windows itself can't reload yet (doc/plans/dynamic_modules.md). In wsl it can: bash bsh/reload.sh --wsl${*:+ $*}" >&2
        exit 2
    fi
    for option in "$@"; do
        shift
        [[ ${option} == --wsl ]] || set -- "$@" "${option}"
    done
    exec bash bsh/devops/wsl.sh bsh/reload.sh "$@"
fi
source bsh/devops/objects.sh
source bsh/devops/open_program.sh
source bsh/shared/game.sh
game="${zox_game_name}"
named=0
action=reload
while (( $# )); do
    case $1 in
        --restart|--stop) action=${1#--} ;;
        --wsl) ;;       # there already
        --game)
            shift
            game=${1-}
            named=1
            link_sample "${game}"
            [[ ${game} =~ ^[a-z_0-9]+$ && -f gam/${game}/_.c ]] || { echo "!! no game [${game}]" >&2; exit 2; }
            ;;
        *) sed -n '2,8s/^# \?//p' "$0" >&2; exit 2 ;;
    esac
    shift
done
if [[ ${action} == stop && ${named} == 0 ]]; then
    for open in $(open_games); do
        lock_program "${open}"
        stop_program "${open}"
        unlock_program
    done
    exit
fi
lock_program "${game}"
if [[ ${action} == stop ]]; then
    stop_program "${game}"
elif [[ ${action} == restart ]] || ! is_open "${game}"; then
    start_program "${game}"
else
    began=${EPOCHREALTIME/[^0-9]/}
    if ! reload_program "${game}"; then
        echo "!! ${open_why}"
        [[ ${open_why} == "it doesn't build" ]] || echo "   bash bsh/reload.sh --restart"
        exit 1
    fi
    if (( ${#open_changed[@]} )); then
        echo "+ reloaded [${open_changed[*]}] in [$(( (${EPOCHREALTIME/[^0-9]/} - began) / 1000 ))] ms"
    else
        echo "+ nothing changed"
    fi
fi
