#!/usr/bin/env bash
# Focused check of bsh/ui/stats.sh, run apart from the module suites (bash bsh/tests/stats_menu.sh, about 40 seconds):
#   every stat in its list prints something and exits 0 in a pipe, asks nothing, and leaves git status as it was
set -euo pipefail
cd "$(dirname "$0")/../.."
before=$(git status --porcelain)
stats=$(bash bsh/ui/stats.sh < /dev/null | cut -f1)
[[ -n ${stats} ]] || { echo 'the list is empty' >&2; exit 1; }
failed=0
for stat in ${stats}; do
    desc=$(bash bsh/ui/stats.sh list | grep "^${stat}"$'\t' | cut -f3)
    arg=''
    [[ ${desc} == *'[module]'* ]] && arg=chunks
    out=$(bash bsh/ui/stats.sh "${stat}" ${arg} < /dev/null) || { echo "FAILED ${stat}: exit $?" >&2; failed=1; continue; }
    [[ $(wc -l <<< "${out}") -ge 2 ]] || { echo "FAILED ${stat}: prints ${out:-nothing}" >&2; failed=1; continue; }
    [[ ${out} != *$'\e'* ]] || { echo "FAILED ${stat}: colours in a pipe" >&2; failed=1; continue; }
    echo "ok ${stat}"
done
# two words name a stat, --sort changes the order, a stat that is not there fails
[[ $(bash bsh/ui/stats.sh code size | sed -n 3p) == "$(bash bsh/ui/stats.sh code_size | sed -n 3p)" ]] || { echo 'FAILED two words' >&2; failed=1; }
[[ $(bash bsh/ui/stats.sh --sort -1 code_files | sed -n 2p) != "$(bash bsh/ui/stats.sh code_files | sed -n 2p)" ]] || { echo 'FAILED --sort' >&2; failed=1; }
if bash bsh/ui/stats.sh no_such_stat > /dev/null 2>&1; then echo 'FAILED a stat that is not there passed' >&2; failed=1; fi
[[ $(git status --porcelain) == "${before}" ]] || { echo 'FAILED git status changed' >&2; failed=1; }
exit ${failed}
