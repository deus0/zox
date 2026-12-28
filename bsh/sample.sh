#!/usr/bin/env bash
# The samples of sam/: pick one, it's built and run
#   bash bsh/sample.sh                   the menu of them, back in it when one is closed (in a pipe: the list)
#   bash bsh/sample.sh <name> [args]     one straight, args go to its build (bsh/build.sh), i.e. bash bsh/sample.sh cube --vulkan
#   bash bsh/sample.sh list              each and what it shows
set -euo pipefail
cd "$(dirname "$0")/.."
source bsh/find/pick.sh
source bsh/devops/host.sh

# in the readme's order of learning, then those not in it yet
sample_list() {
    local name listed
    listed=$(sed -n 's/^| \[\([a-z_0-9]*\)\]([^)]*) | [^[|]*|$/\1/p' sam/readme.md)
    for name in ${listed} $(sample_names | grep -vxF "${listed}"); do
        printf '%s\t%s\n' "${name}" "$(sed -n '1s/^\/\/ *[a-z_0-9]*: *//; 1s/\. .*//; 1p' "$(find_sample "${name}")/_.c")"
    done
}

if (( ! $# )) && [[ -t 0 && -t 1 ]]; then
    while choice=$(sample_list | zox_pick=1 pick_line sample "cat sam/*/{1}/_.c" --no-select-1 --layout=reverse \
        --header='enter build and run   esc quit'); [[ -n ${choice} ]]; do
        bash bsh/build.sh "${choice%%$'\t'*}" --logs --run || read -rp "it stopped with an error, enter for the menu "
    done
    exit 0
fi
name=${1:-list}
shift || true
if [[ ${name} == list ]]; then sample_list; exit 0; fi
if [[ ! ${name} =~ ^[a-z_0-9]+$ || -z $(find_sample "${name}") ]]; then
    echo "!! no sample [${name}], see: bash bsh/sample.sh list" >&2
    exit 2
fi
exec bash bsh/build.sh "${name}" --logs --run "$@"
