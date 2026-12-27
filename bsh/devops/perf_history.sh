#!/usr/bin/env bash
# Adds a run's perf numbers to the ones before: what the site's /perf/ page draws (.github/workflows/perf.yml)
#   bash bsh/devops/perf_history.sh <perf.tsv> <history.tsv> <date> <sha> [runs kept, 90]
#   perf.tsv, bsh/tests/perf.sh --tsv: module/test, what, value, unit
#   history.tsv, oldest run first: date, sha, test, what, value, unit; made if it isn't there, its oldest runs dropped
set -euo pipefail
new="${1:?the new perf.tsv}"
history="${2:?the history.tsv}"
date="${3:?the date}"
sha="${4:?the commit}"
keep="${5:-90}"
if [[ ! -s "${new}" ]]; then
    echo "!! no numbers in [${new}], the history stays as it is"
    exit 1
fi
touch "${history}"
work="$(mktemp -d)"
trap 'rm -f -- "${work}/all" "${work}/out"; rmdir -- "${work}"' EXIT
cp -- "${history}" "${work}/all"
while IFS=$'\t' read -r tst what value unit; do
    printf '%s\t%s\t%s\t%s\t%s\t%s\n' "${date}" "${sha}" "${tst}" "${what}" "${value}" "${unit}"
done < "${new}" >> "${work}/all"
# the first run kept: a run is its date
first="$(cut -f1 "${work}/all" | uniq | tail -n "${keep}" | head -n 1)"
while IFS= read -r line; do
    [[ "${line%%$'\t'*}" < "${first}" ]] || printf '%s\n' "${line}"
done < "${work}/all" > "${work}/out"
cp -- "${work}/out" "${history}"
echo "+ [${history}] has [$(cut -f1 "${history}" | uniq | wc -l)] runs, this one's [$(wc -l < "${new}")] numbers"
