#!/usr/bin/env bash
# Every sample (sam/) built and started once: tst boots in each, exit 0 if none failed
#   bash bsh/tests/samples.sh [part/parts]   only a part of them, as 2/3: every third from the second
set -uo pipefail
cd "$(dirname "$0")/../.."
failed=()
source bsh/devops/host.sh
part="${1:-1/1}"
[[ "${part}" =~ ^([1-9][0-9]*)/([1-9][0-9]*)$ ]] && (( BASH_REMATCH[1] <= BASH_REMATCH[2] )) || { echo "!! no part [${part}], i.e. 2/3" >&2; exit 1; }
skip=$((BASH_REMATCH[1] - 1)) parts=${BASH_REMATCH[2]} index=0
sample_names > /dev/null || exit 1
for sample in $(sample_names); do
    (( index++ % parts == skip )) || continue
    echo "+ sample [${sample}]"
    zox_tst_game=${sample} bash bsh/tst.sh boots --fresh || failed+=("${sample}")
done
if (( ${#failed[@]} )); then
    echo "!! samples failed [${failed[*]}]" >&2
    exit 1
fi
