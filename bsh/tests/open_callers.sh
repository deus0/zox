#!/bin/bash
# Ten callers at once on the open program (bsh/reload.sh), a test of maths edited eight times between them: each has to run
#  code no older than when it asked. The edit is taken back at the end
#   bash bsh/reload.sh && bash bsh/tests/open_callers.sh
set -uo pipefail
cd "$(dirname "$0")/../.."
source=src/maths/tst/perlin2.c
folder=$(mktemp -d tst/open_callers.XXXXXX)
export zox_tst_slots=0      # all of them at once
cp "${source}" "${folder}/source"
trap 'cp "${folder}/source" "${source}"' EXIT

edit() {
    sed "s/^static void zox_tst_perlin_check(ecs\* world) {/&\n    zox_log(\"[tst] edit $1;\");/" "${folder}/source" > "${folder}/edited"
    cp "${folder}/edited" "${source}"
    echo "$1" > "${folder}/now"
}
call() {
    local log=${folder}/$1 before after ran
    before=$(< "${folder}/now")
    bash bsh/tst.sh "$2" > "${log}" 2>&1 || { echo "!! $1 [$2] failed, see [${log}]"; return 1; }
    after=$(< "${folder}/now")
    grep -q '^> in the open program' "${log}" || { echo "!! $1 [$2] wasn't in the open program, see [${log}]"; return 1; }
    grep -qF "[$2] PASSED" "${log}" || { echo "!! $1 [$2] has another test's answer, see [${log}]"; return 1; }
    [[ $2 == maths_perlin ]] || return 0
    ran=$(sed -n 's/.*\[tst\] edit \([0-9]*\);.*/\1/p' "${log}")
    # written before the number is: one more can be in already
    [[ -n ${ran} ]] && (( ran >= before && ran <= after + 1 )) && return 0
    echo "!! $1 asked at edit [${before}], ran [${ran}], done at [${after}]"
    return 1
}

edit 0
for i in {1..8}; do sleep 0.7; edit "$i"; done &
callers=()
for name in maths_perlin maths_perlin pal_rules maths_perlin maths_perlin3 maths_perlin zoxball_catch maths_perlin maths_perlin capture_chance; do
    call "${#callers[@]}" "${name}" &
    callers+=($!)
    sleep 0.3
done
failed=0
for caller in "${callers[@]}"; do wait "${caller}" || failed=$((failed + 1)); done
wait
echo "${#callers[@]} callers, [${failed}] failed"
(( ! failed ))
