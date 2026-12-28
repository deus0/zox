#!/usr/bin/env bash
# Runs the perf tests (zox_tst_set_perf) and reports their numbers (zox_tst_perf), each against the last report's
#   bash bsh/tests/perf.sh                          every perf test (bsh/tst.sh's debug build), prints the report
#   bash bsh/tests/perf.sh perf_wfc perf_meshing    only these
#   bash bsh/tests/perf.sh --save                   also adds it to doc/stats/perf.md, a section for this commit (newest
#                                             first): commit it with the change it measures, git keeps the history
#   bash bsh/tests/perf.sh --tsv perf.tsv          also writes them raw, a line each: module/test, what, value, unit (ci's, perf_history.sh)
#                                             a failed test's are left out
#   bash bsh/tests/perf.sh --kind stress [--save]   the stress tests (zox_tst_set_stress) at far 10 instead, a type of their own: saved to doc/stats/stress.md.
#                                             By hand: CI doesn't run them
#   other arguments go to bsh/tst.sh (--nobuild, --release, --gpu)
# A number is lower is better; a change past 10% is flagged (!! slower, ++ faster). Run on the same machine and build
#   to compare: the section names both.
set -uo pipefail
cd "$(dirname "$0")/../.."
save=0
kind=perf
tsv=""
tests=()
args=()
while [[ $# -gt 0 ]]; do
    arg="$1"
    shift
    case "${arg}" in
        --tsv) tsv="${1:?--tsv needs a file}"; shift ;;
        --save) save=1 ;;
        --kind) kind="${1:?--kind needs perf or stress}"; shift ;;
        --far) args+=(--far "${1:?--far needs a distance}"); shift ;;
        --*) args+=("${arg}") ;;
        *) tests+=("${arg}") ;;
    esac
done
log_dir="${zox_tst_dir:-tst}"
[[ ${kind} == perf || ${kind} == stress ]] || { echo "!! --kind is perf or stress"; exit 2; }
[[ ${kind} == stress && " ${args[*]} " != *" --far "* ]] && args+=(--far 10)
report="doc/stats/${kind}.md"
if [[ ${#tests[@]} == 0 ]]; then
    bash bsh/tst.sh list "${args[@]}" > /dev/null || { echo "!! couldn't list the tests"; exit 2; }
    mapfile -t tests < <(grep -aoP "\[tst\] ${kind}: \K\S+" "${log_dir}/list.log")
    [[ ${#tests[@]} == 0 ]] && { echo "!! no ${kind} tests in ${log_dir}/list.log"; exit 2; }
    [[ " ${args[*]} " != *" --nobuild "* ]] && args+=(--nobuild)
fi
# each number's last value: "test what" -> its newest section's (a run of only some tests keeps the others')
declare -A last=()
if [[ -f "${report}" ]]; then
    while IFS=$'\t' read -r key value; do
        [[ -z "${last["${key}"]+x}" && -n "${value}" ]] && last["${key}"]="${value}"
    done < <(awk -F'|' '/^\| [a-z_0-9]+ \| [a-z_0-9]+ \|/ {
        gsub(/ /, "", $2); gsub(/ /, "", $3); split($4, v, " "); print $2 " " $3 "\t" v[1] }' "${report}")
fi
build=debug
[[ " ${args[*]} " == *" --release "* ]] && build=release
sha="$(git rev-parse --short HEAD)"
git diff --quiet HEAD -- src gam 2>/dev/null || sha="${sha}+changes"
section="## $(date +%F) \`${sha}\` $(git log -1 --format=%s | cut -c1-60) (${build}, $(hostname))"
rows=()
failed=0
[[ -n "${tsv}" ]] && : > "${tsv}"
for tst in "${tests[@]}"; do
    echo "> ${tst}" >&2
    passed=1
    bash bsh/tst.sh "${tst}" "${args[@]}" > /dev/null 2>&1 || { passed=0; failed=1; rows+=("| ${tst} | failed | | | !! failed |"); }
    [[ " ${args[*]} " != *" --nobuild "* ]] && args+=(--nobuild)
    # its log's folder is its module's: tst/<module>/<test>/<test>.log
    log="$(ls "${log_dir}"/*/"${tst}/${tst}.log" 2> /dev/null | head -n 1)"
    module="${log%/*/*}"
    while read -r what value unit; do
        value="${value#[}"
        value="${value%]}"
        [[ -n "${tsv}" && ${passed} == 1 ]] && printf '%s\t%s\t%s\t%s\n' "${module##*/}/${tst}" "${what}" "${value}" "${unit%%,*}" >> "${tsv}"
        before="${last["${tst} ${what}"]:-}"
        change=""
        if [[ -n "${before}" ]]; then
            change="$(awk -v a="${before}" -v b="${value}" 'BEGIN { if (a == 0) { print (b == 0 ? "0%" : "new"); exit }
                p = (b - a) / a * 100; f = p > 10 ? " !! slower" : p < -10 ? " ++ faster" : ""; printf "%+.0f%%%s", p, f }')"
            before="${before} ${unit}"
        fi
        rows+=("| ${tst} | ${what} | ${value} ${unit} | ${before} | ${change} |")
    done < <(grep -aoP "\[tst\] \[perf\] ${tst} \K.*" "${log:-/dev/null}")
done
table="$(printf '%s\n' "${section}" "" "| test | what | value | last | change |" "|---|---|---|---|---|" "${rows[@]}")"
echo "${table}"
if [[ ${save} == 1 ]]; then
    if [[ ! -f "${report}" ]]; then
        printf '%s\n' "# ${kind^} reports" "" "bash bsh/tests/perf.sh --kind ${kind} --save: the ${kind} tests' numbers (zox_tst_perf) a commit, newest first," \
            "each against the one before (lower is better). Compare runs of the same build on the same machine." "" > "${report}"
    fi
    awk -v table="${table}" '!done && /^## / { print table; print ""; done = 1 } { print } END { if (!done) print table }' \
        "${report}" > "${report}.tmp" && mv "${report}.tmp" "${report}"
    echo "> ${report}"
fi
exit ${failed}
