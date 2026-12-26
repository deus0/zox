#!/usr/bin/env bash
# Keeps a headless program running and tries a module's change in it: only that module built, loaded, its tests run
#   bash bsh/tool.sh reload start [game]           built with build.sh --reload, then started
#   bash bsh/tool.sh reload <module> [tests..]     that module (pals, zoxel/blocks) built and loaded, then each test by its
#          name (all: the module's own headless ones), on the world as it was started, a copy of the program each.
#          Exit 0 if it's taken and all pass
#   bash bsh/tool.sh reload stop
#   the program's log is tst/reload/program.log, a test's tst/reload/<test>.log
set -euo pipefail
cd "$(dirname "$0")/../.."
dir="${PWD}/tst/reload"
program=tst/bin/tst_reload
mkdir -p "${dir}"
pid="$(cat "${dir}/program.pid" 2> /dev/null || true)"
running() { [[ -n ${pid} && "$(cat "/proc/${pid}/comm" 2> /dev/null)" == tst_reload* ]]; }
stop() { if running; then kill "${pid}"; fi; }
# waits for a line of a file, from a line on: its text, or fails after some seconds
wait_line() {
    local file=$1 from=$2 line=$3 seconds=$4 end=$((SECONDS + $4))
    until tail -n "+${from}" "${file}" 2> /dev/null | grep -am 1 -- "${line}"; do
        if ! running || (( SECONDS > end )); then
            echo "!! no [${line}] in [${file}]" >&2
            return 1
        fi
        sleep 0.02
    done
}
# a test run in a copy of the program, its output in tst/reload/<test>.log, till it ends
run_copy() {
    local test=$1 from copy
    from=$(($(wc -l < "${dir}/ctl.out") + 1))
    : > "${dir}/${test}.log"
    echo "test ${test} ${dir}/${test}.log" > "${dir}/ctl"
    copy="$(wait_line "${dir}/ctl.out" "${from}" "^test ${test} process" 10)"
    # done, it's a zombie till the program looks
    while [[ "$(sed -n 's/^State:\t\(.\).*/\1/p' "/proc/${copy##* }/status" 2> /dev/null)" == [^Z] ]]; do sleep 0.02; done
}
case "${1:-}" in
    start)
        stop
        unlink "${dir}/ctl.out" 2> /dev/null || true
        bash bsh/build.sh "${2:-zoxel}" --headless --logs --reload --out "${program}" > "${dir}/build.log" 2>&1 ||
            { grep -m 5 -a "error\|!!" "${dir}/build.log" || tail "${dir}/build.log"; exit 1; }
        setsid stdbuf -oL "${program}/tst_reload.bin" --singlethread --nosaves --tiny --control "${dir}/ctl" \
            > "${dir}/program.log" 2>&1 < /dev/null &
        pid=$!
        echo "${pid}" > "${dir}/program.pid"
        sleep 0.1
        wait_line "${dir}/ctl.out" 1 "^ready" 60
        echo "> running [${pid}], log [${dir}/program.log]"
        ;;
    stop)
        stop
        ;;
    "")
        sed -n '2,9p' "$0"
        ;;
    *)
        running || { echo "!! nothing runs: bash bsh/tool.sh reload start" >&2; exit 2; }
        module=$1
        library="$(bash bsh/devops/library.sh "${module}" "${program}" 2> "${dir}/build.log")" ||
            { grep -m 5 -a "error\|!!" "${dir}/build.log" || tail "${dir}/build.log"; exit 1; }
        shift
        from=$(($(wc -l < "${dir}/program.log") + 1))
        echo "load ${library}" > "${dir}/ctl"
        line="$(wait_line "${dir}/program.log" "${from}" '\[reload\].*\(loaded, \|refused\)' 10)"
        tail -n "+${from}" "${dir}/program.log" | grep -a '\[reload\]' | sed 's/^/    /'
        [[ ${line} != *refused* ]] || exit 1
        code=0
        tests=("$@")
        if [[ $* == all ]]; then
            folder=src/${module}
            [[ ${module} != */* ]] || folder=gam/${module}
            run_copy list
            mapfile -t tests < <(grep -aoP "module-test: \K($(grep -rhoP --include='*.c' '^\s*zox_module\(\K\w+' "${folder}" | paste -sd'|')) \S+ headless$" "${dir}/list.log" | cut -d' ' -f2)
        fi
        for test in "${tests[@]}"; do
            run_copy "${test}"
            grep -a '\[tst\]' "${dir}/${test}.log" | sed '/unknown test/q; s/^/    /' || true
            if ! grep -aq "\[tst\] \[${test}\] PASSED" "${dir}/${test}.log"; then
                echo "!! [${test}] failed, log [tst/reload/${test}.log]"
                code=1
            fi
        done
        exit ${code}
        ;;
esac
