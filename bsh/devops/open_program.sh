#!/usr/bin/env bash
# The headless programs open in this worktree, one a game, their modules reloaded and their tests asked for: sourced by
#  bsh/reload.sh and bsh/tests/open.sh, from the repo's folder
#   - a program's folder is tst/reload/<game>/: its pid, its log, its control pipe (ctl, answers in ctl.out), the sums of the
#     sources it runs (sources), tests/ a log a run. Its binary is tst/bin/tst_reload_<game>/
#   - it's open if that pid runs that binary, whatever its folder says
#   - changes go in under its lock (flock on a file nobody removes: a caller gone has let go). A test is asked for under it
#     too, so its copy is of a program with every change made before; then it's let go, the copy runs beside others

open_binary() { echo "${PWD}/tst/bin/tst_reload_$1/tst_reload_$1.bin"; }

is_open() {
    local pid binary
    pid=$(cat "tst/reload/$1/pid" 2> /dev/null) || return 1
    # built again since, its file's another: "(deleted)"
    binary=$(readlink "/proc/${pid:-none}/exe" 2> /dev/null) && [[ ${binary% (deleted)} == "$(open_binary "$1")" ]]
}

# their games, the newest built first. One whose game isn't linked here any more is closed: its sources are gone, nothing builds for it
open_games() {
    local game
    for game in $(ls -t tst/reload/*/pid 2> /dev/null); do
        game=${game%/pid}
        game=${game##*/}
        is_open "${game}" || continue
        [[ -f gam/${game}/_.c ]] && echo "${game}" || stop_program "${game}"
    done
}

# one at a time from here to unlock_program, or this script's end
lock_program() {
    mkdir -p "tst/reload/$1/tests"
    exec {open_lock}> "tst/reload/$1/lock"
    if ! flock --nonblock "${open_lock}"; then
        echo "> another has [$1], waiting"
        flock "${open_lock}"
    fi
}
unlock_program() { exec {open_lock}>&-; }

# a line of a file from a line on, once it's there; fails after some seconds, or if the program closed
wait_line() {
    local game=$1 file=$2 from=$3 line=$4 end=$((SECONDS + $5))
    until tail -n "+${from}" "${file}" 2> /dev/null | grep -aFm 1 -- "${line}"; do
        if (( SECONDS > end )) || ! is_open "${game}"; then
            return 1
        fi
        sleep 0.01
    done
}

line_count() { wc -l 2> /dev/null < "$1" || echo 0; }

# every source a game's program is made of, by content
source_sums() { find -L src "gam/$1" -name '*.c' -type f | LC_ALL=C sort | xargs -d '\n' sha256sum; }

stop_program() {
    local pid
    is_open "$1" || return 0
    pid=$(< "tst/reload/$1/pid")
    kill "${pid}"
    while is_open "$1"; do sleep 0.02; done
}

# built and started, in place of the one open. Under its lock
start_program() {
    local game=$1 folder=tst/reload/$1 binary
    binary=$(open_binary "${game}")
    stop_program "${game}"
    echo "> building [${game}], a minute or more"
    # as they were when it began: a file saved during it is a change
    source_sums "${game}" > "${folder}/building"
    bash bsh/build.sh "${game}" --headless --logs --reload --out "${binary%/*}" > "${folder}/build.log" 2>&1 ||
        { show_errors "${folder}/build.log"; return 1; }
    mv "${folder}/building" "${folder}/sources"
    : > "${folder}/stale"
    : > "${folder}/refused"
    : > "${folder}/ctl.out"
    zox_tst_dir="${PWD}/tst" setsid stdbuf -oL "${binary}" --singlethread --nosaves --tiny --control "${PWD}/${folder}/ctl" \
        > "${folder}/program.log" 2>&1 < /dev/null {open_lock}>&- &
    echo $! > "${folder}/pid"
    sleep 0.1
    if ! wait_line "${game}" "${folder}/ctl.out" 1 ready 60 > /dev/null; then
        echo "!! it didn't start, see [${folder}/program.log]"
        return 1
    fi
    echo "+ open [${game}], process [$(< "${folder}/pid")]"
}

show_errors() { grep -m 5 -a "error\|!!" "$1" || tail -n 5 "$1"; }

# the modules whose sources aren't as the program has them, one a line; "restart <file>" for one that's no module's
find_changed() {
    local game=$1 file below
    below=" $(game_modules "${game}" | paste -sd' ') "
    LC_ALL=C comm -3 <(LC_ALL=C sort "tst/reload/${game}/sources") <(LC_ALL=C sort "$2") | grep -oE '(src|gam)/.*' | while IFS= read -r file; do
        IFS=/ read -r _ first second _ <<< "${file}"
        if [[ ${file} == gam/* ]]; then
            [[ ${below} == *" ${second} "* ]] && echo "${game}/${second}" || echo "${game}"
        elif [[ ${first} == _ || ${file} != src/*/* ]] || ! split_modules | grep -qx "${first}"; then
            echo "restart ${file}"
        else
            echo "${first}"
        fi
    done | sort -u
}

# not tried again till something else changes. Under its lock
refuse_change() {
    open_why=${open_why#!! }
    echo "${open_why}" > "$1/refused"
    cp "$1/sources.now" "$1/sources.refused"
}

# what changed since is built and taken in. 0: the program is as the sources are. 1: it isn't, why is in open_why (a line)
#  - open_changed: the modules. Under its lock
reload_program() {
    local game=$1 folder=tst/reload/$1 changed restart first from sums program header code=0
    local -a built
    open_why=""
    open_changed=()
    sums=${folder}/sources.now
    source_sums "${game}" > "${sums}"
    if ! cmp -s "${sums}" "${folder}/sources"; then
        # tried already, and no other since
        if [[ -s ${folder}/refused ]] && cmp -s "${sums}" "${folder}/sources.refused"; then
            open_why=$(< "${folder}/refused")
            return 1
        fi
        changed=$(find_changed "${game}" "${sums}")
        restart=$(grep -m 1 '^restart ' <<< "${changed}") || true
        if [[ -n ${restart} ]]; then
            open_why="[${restart#restart }] changed, core or no module of it: that needs a restart"
            return 1
        fi
        mapfile -t open_changed <<< "${changed}"
        echo "> changed [${open_changed[*]}]"
        program=$(dirname "$(open_binary "${game}")")
        bash bsh/devops/library.sh "${program}" "${open_changed[@]}" > "${folder}/load" 2> "${folder}/build.log" || code=$?
        if [[ ${code} == 3 ]]; then
            open_why=$(tail -n 1 "${folder}/build.log")
            refuse_change "${folder}"
            return 1
        elif [[ ${code} != 0 ]]; then
            show_errors "${folder}/build.log"
            open_why="it doesn't build"
            return 1
        fi
        # and those that have a changed #define or constant of theirs built in
        mapfile -t built < "${program}/built"
        (( ${#built[@]} == ${#open_changed[@]} )) || echo "> with those using it [$(printf '%s\n' "${built[@]}" | grep -vxFf <(printf '%s\n' "${open_changed[@]}") | paste -sd' ')]"
        open_changed=("${built[@]}")
        read -r first < "${folder}/load"
        from=$(($(line_count "${folder}/program.log") + 1))
        echo "load ${PWD}/${folder}/load" > "${folder}/ctl"
        if ! first=$(wait_line "${game}" "${folder}/program.log" "${from}" "ms: ${first}" 60); then
            open_why="the program closed or hangs, see [${folder}/program.log]"
            return 1
        fi
        tail -n "+${from}" "${folder}/program.log" | grep -a '\[reload\].* registered ' | sed 's/^.*\[reload\]/   /' || true
        if [[ ${first} == *"took [0]"* ]]; then
            open_why=$(tail -n "+${from}" "${folder}/program.log" | grep -am 1 'refused' | sed 's/^.*\[reload\] //; s/\x1b\[0m//')
            refuse_change "${folder}"
            return 1
        fi
        mv "${sums}" "${folder}/sources"
        for header in "${open_changed[@]}"; do
            [[ ${header} == "${game}" || ${header} == */* ]] && header=gam/${header} || header=src/${header}
            cp --parents "${header}/_.h" "${program}/headers"
        done
        tail -n "+${from}" "${folder}/program.log" | grep -a '\[reload\].* stale' | sed 's/^.*\[reload\] //; s/\x1b\[0m//' >> "${folder}/stale" || true
    fi
    if [[ -s ${folder}/stale ]]; then
        open_why=$(head -n 1 "${folder}/stale")
        return 1
    fi
}

# a test (or list) run in a copy of the program, its output to a file of its own: the copy's process, once it began.
#  Under its lock
ask_test() {
    local game=$1 name=$2 log=$3 answer
    echo "test ${name} ${log}" > "tst/reload/${game}/ctl"
    answer=$(wait_line "${game}" "tst/reload/${game}/ctl.out" 1 "test ${log} process" 20) || return 1
    echo "${answer##* }"
}

# till a copy ends, killed after some seconds: it's a zombie till the program looks
wait_copy() {
    local end=$((SECONDS + $2))
    while [[ "$(sed -n 's/^State:\t\(.\).*/\1/p' "/proc/$1/status" 2> /dev/null)" == [^Z] ]]; do
        if (( SECONDS > end )); then
            kill -9 "$1" 2> /dev/null
            return 1
        fi
        sleep 0.01
    done
}
