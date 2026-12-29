#!/usr/bin/env bash
# bsh/tst.sh's: a test by name run in a copy of the program open here (bsh/reload.sh), once it has every change. None open, or
#  a change it can't take in (core, a component): it's built and started here first, so nobody has to remember to
#  Only when that's as true as a fresh one: a headless test with nothing asked for that needs a program of its own
#   bash bsh/tests/open.sh <name> [options]   exit 0 passed, 1 failed, 2 it doesn't build, 75 it's for a fresh one (said why)
#   - of more than one open it's the newest built that has the test, --game <name> (or zox_tst_game) says which
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/objects.sh
source bsh/devops/open_program.sh
source bsh/shared/game.sh
source bsh/tests/machines.sh
fresh() { echo "> fresh: $1"; exit 75; }
begin() { bash bsh/tests/slot.sh bash bsh/reload.sh --restart --game "$1" || exit 2; }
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
# a name mistyped is said at once, not after a build (a rate on its end is added by its test, physics/tst)
if ! grep -rqF --include='*.c' "\"${name%_[13]0fps}\"" src gam/*/; then
    echo "!! unknown test [${name}], bash bsh/tst.sh list has them"
    exit 1
fi
[[ -z ${machine_tests[${name%_client}]:-} ]] || fresh "[${name}] is several programs, each on a machine of its own"
seconds=${zox_tst_timeout:-200}
games=$(open_games)
if [[ -z ${games} ]] || { [[ -n ${game} ]] && ! grep -qx "${game}" <<< "${games}"; }; then
    begin "${game:-${zox_game_name}}"
    games=${game:-${zox_game_name}}
fi
for open in ${games}; do
    [[ -z ${game} || ${game} == "${open}" ]] || continue
    # what this says first is where it ran, so what the reload says waits for that
    lock_program "${open}" > /dev/null
    tests=${PWD}/tst/reload/${open}/tests
    log=${tests}/${name}_${EPOCHREALTIME/[^0-9]/}_$$.log
    if ! is_open "${open}" || ! reload_program "${open}" > "${log}.reload"; then
        if [[ ${open_why:-} == "it doesn't build" ]]; then
            cat "${log}.reload"
            rm -f "${log}.reload"
            exit 2
        fi
        # what goes in only at a start
        echo "> ${open_why:-[${open}] closed}"
        unlock_program
        begin "${open}"
        lock_program "${open}" > /dev/null
        : > "${log}.reload"
    fi
    if ! copy=$(ask_test "${open}" list "${log}.list") || ! wait_copy "${copy}" 20; then
        why="[${open}] is open but doesn't answer"
    elif ! grep -aqE "\[tst\] module-test: \S+ ${name} (manual )?headless\$" "${log}.list"; then
        why="[${name}] isn't a headless test of the open [${open}]"
    elif grep -aqE "\[tst\] module-test: reload ${name} " "${log}.list"; then
        why="[${name}] is of reload, it needs a program of its own"
    elif grep -aqE "\[tst\] (perf|stress|args|sweep|tool|game): ${name}( |\$)" "${log}.list"; then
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
