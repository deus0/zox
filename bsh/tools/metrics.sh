#!/usr/bin/env bash
# The numbers tests log ([metric] lines: how fast it gets going, how far it slides ..), kept, and beside an earlier run's
#   bash bsh/tool.sh metrics <test>.. [--game <game>] [--as <name>] [--against <name>] [--nobuild]
#   - kept in out/metrics/<name>/<test>.txt (name: last). Run it before a change --as before, after it --against before
#   - against: only the lines that changed, each number that did as before>now; and what passed or failed
#   - a test that writes frames as a table (<name>.csv in its folder) has it kept too, to plot
set -uo pipefail
cd "$(dirname "$0")/../.."
tests=() game=() name=last against="" build=()
while (( $# )); do
    case "$1" in
        --game) game=(--game "$2"); shift 2 ;;
        --as) name="$2"; shift 2 ;;
        --against) against="$2"; shift 2 ;;
        --nobuild) build=(--nobuild); shift ;;
        -*) echo "!! unknown [$1]"; exit 1 ;;
        *) tests+=("$1"); shift ;;
    esac
done
(( ${#tests[@]} )) || { sed -n '2,6p' "$0"; exit 1; }
[[ -z ${against} || -d out/metrics/${against} ]] || { echo "!! nothing kept as [${against}]"; exit 1; }
out="out/metrics/${name}"
mkdir -p "${out}"
failed=0
for tst in "${tests[@]}"; do
    log="${out}/${tst}.log"
    bash bsh/tst.sh "${tst}" ${game[@]+"${game[@]}"} ${build[@]+"${build[@]}"} > "${log}" 2>&1
    build=(--nobuild)
    result=$(grep -aoE "\[${tst}\] (PASSED|FAILED) \[[0-9/]*\]" "${log}" | head -1)
    [[ ${result} == *PASSED* ]] || failed=1
    echo "${result:-[${tst}] never ran, see [${log}]}"
    # (a failed test's log is shown again under it, after a bar)
    grep -a '\[metric\]' "${log}" | grep -avE '^ *\|' | sed 's/.*\[metric\] *//' > "${out}/${tst}.txt"
    while read -r table; do cp "${table}" "${out}/${tst}.csv"; done < <(find tst -path "*/${tst}/*.csv" -newer "${out}" 2> /dev/null | head -1)
    if [[ -n ${against} && -f out/metrics/${against}/${tst}.txt ]]; then
        # line by line: a test logs the same ones in the same order
        awk 'NR == FNR { was[FNR] = $0; next }
            $0 != was[FNR] { n = split($0, now, " "); split(was[FNR], old, " "); line = ""
                for (i = 1; i <= n; i++) line = line (i > 1 ? " " : "") (now[i] == old[i] || old[i] == "" ? now[i] : old[i] ">" now[i])
                print "  " line; changed++ }
            END { if (!changed) print "  no change" }' "out/metrics/${against}/${tst}.txt" "${out}/${tst}.txt"
    else
        sed 's/^/  /' "${out}/${tst}.txt"
    fi
done
echo "+ [${out}]"
exit "${failed}"
