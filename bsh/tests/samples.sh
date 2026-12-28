#!/usr/bin/env bash
# Every sample (sam/) built and started once: tst boots in each, exit 0 if none failed
#   bash bsh/tests/samples.sh
set -uo pipefail
cd "$(dirname "$0")/../.."
failed=()
source bsh/devops/host.sh
sample_names > /dev/null || exit 1
for sample in $(sample_names); do
    echo "+ sample [${sample}]"
    zox_tst_game=${sample} bash bsh/tst.sh boots --fresh || failed+=("${sample}")
done
if (( ${#failed[@]} )); then
    echo "!! samples failed [${failed[*]}]" >&2
    exit 1
fi
