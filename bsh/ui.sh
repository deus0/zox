#!/usr/bin/env bash
# The terminal menus of bsh/ui/: pick one, or name it
#   bash bsh/ui.sh                   the menu of them, back in it when one is left (in a pipe: the list)
#   bash bsh/ui.sh <name> [args]     one straight (bsh/ui/<name>.sh), i.e. bash bsh/ui.sh stats overview
#   bash bsh/ui.sh list              each and its first line
# Adding one is adding its script to bsh/ui/, its second line says what it is; what they share is in bsh/ui/shared/
set -euo pipefail
cd "$(dirname "$0")/.."
source bsh/find/pick.sh

ui_list() {
    local file
    for file in bsh/ui/*.sh; do printf '%s\t%s\n' "$(basename "${file}" .sh)" "$(sed -n '2s/^# *//p' "${file}")"; done
}

if (( ! $# )) && [[ -t 0 && -t 1 ]]; then
    while choice=$(ui_list | zox_pick=1 pick_line ui "sed -n '2,/^[^#]/s/^# \{0,1\}//p' bsh/ui/{1}.sh" --no-select-1 --layout=reverse \
        --header='enter open   esc quit'); [[ -n ${choice} ]]; do
        bash "bsh/ui/${choice%%$'\t'*}.sh" || true
    done
    exit 0
fi
name=${1:-list}
shift || true
if [[ ${name} == list ]]; then ui_list; exit 0; fi
if [[ ! ${name} =~ ^[a-z_0-9]+$ || ! -f bsh/ui/${name}.sh ]]; then
    echo "!! no menu [${name}], see: bash bsh/ui.sh list" >&2
    exit 2
fi
exec bash "bsh/ui/${name}.sh" "$@"
