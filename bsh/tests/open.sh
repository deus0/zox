#!/usr/bin/env bash
# bsh/tst.sh's, when a program is open here (bsh/reload.sh): a test by name run in a copy of it, once it has every change.
#  Only when that's as true as a fresh one: a headless test with nothing asked for that needs a program of its own
#   bash bsh/tests/open.sh <name> [options]   exit 0 passed, 1 failed, 75 it's for a fresh one (said why in a line)
#   - of more than one open it's the newest built that has the test, --game <name> (or zox_tst_game) says which
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/objects.sh
source bsh/devops/open_program.sh
fresh() { echo "> fresh: $1"; exit 75; }
name=$1
game=${zox_tst_game:-}
shift
while (( $# )); do
    case $1 in
        --game) game=${2-}; shift ;;
        --fresh) fresh "asked for" ;;
        *) fresh "[$1] needs a program of its own" ;;
    esac
    shift
done
for own in $(compgen -e zox_tst_); do
    [[ ${own} =~ ^zox_tst_(slot|slots|busy|free|game|timeout)$ ]] || fresh "${own} needs a program of its own"
done
seconds=${zox_tst_timeout:-200}
games=$(open_games)
[[ -n ${games} ]] || exit 75       # none is open, only its folder's here
why="no program of [${game}] is open"
for open in ${games}; do
    [[ -z ${game} || ${game} == "${open}" ]] || continue
    # what this says first is where it ran, so what the reload says waits for that
    lock_program "${open}" > /dev/null
    tests=${PWD}/tst/reload/${open}/tests
    log=${tests}/${name}_${EPOCHREALTIME/[^0-9]/}_$$.log
    if ! is_open "${open}" || ! reload_program "${open}" > "${log}.reload"; then
        why="[${open}] is open but ${open_why:-closed}"
    elif ! copy=$(ask_test "${open}" list "${log}.list") || ! wait_copy "${copy}" 20; then
        why="[${open}] is open but doesn't answer"
    elif ! grep -aqE "\[tst\] module-test: \S+ ${name} headless\$" "${log}.list"; then
        why="[${name}] isn't a headless test of the open [${open}]"
    elif grep -aqE "\[tst\] module-test: (core|reload) ${name} " "${log}.list"; then
        why="[${name}] is of core or reload, theirs need a world of their own"
    elif grep -aqE "\[tst\] (perf|stress|args|sweep|manual|tool|game): ${name}( |\$)" "${log}.list"; then
        why="[${name}] is run in its own way"
    elif ! copy=$(ask_test "${open}" "${name}" "${log}"); then
        why="[${open}] is open but doesn't answer"
    else
        unlock_program
        echo "> in the open program [${open}]"
        cat "${log}.reload"
        rm -f "${log}.reload" "${log}.list"
        wait_copy "${copy}" "${seconds}" || echo "!! killed after [${seconds}] seconds"
        grep -a '\[tst\]' "${log}" | sed 's/^/    /'
        grep -aqF "[tst] [${name}] PASSED" "${log}" && exit 0
        echo "!! failed, see [${log#"${PWD}/"}]"
        exit 1
    fi
    unlock_program
    rm -f "${log}.reload" "${log}.list"
done
fresh "${why}"
