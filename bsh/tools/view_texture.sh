#!/usr/bin/env bash
# A texture to look at and what's wrong with it, from its name or its graph's file
#   bash bsh/tool.sh view_texture <name or file>[,more] [--game <game>] [--seed <n>] [--out <folder>] [--build] [--nobuild]
#   - <folder>/<name>.png (out/view_texture), rows of hard pixels: other seeds; other realms' colours; a tile's looks by its open
#     sides, then an island of it and more of it beside itself; a row of frames for each flow
#   - <name>_<flow>.gif for each flow, 8 times its size
#   - its faults in words, and it fails if there's any
#   - view_texture_graph shows its graph; doc/patterns/textures.md, how to write one
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/texture_sheet.sh
texture_sheet_begin "$@"
status=0
texture_sheet_run || status=1
for first in "${shots}"/*_00.png; do
    [[ -s "${first}" ]] || continue
    flow="${first%_00.png}"
    frames=("${flow}"_[0-9][0-9].png)
    magick -delay 12 -dispose background "${frames[@]}" -filter point -resize 800% -loop 0 "${out}/$(basename "${flow}").gif" &&
        echo "> ${out}/$(basename "${flow}").gif"
    rm -f -- "${frames[@]}"
done
for picture in "${shots}"/*.png; do
    [[ -s "${picture}" ]] || continue
    mv -- "${picture}" "${out}/" && echo "> ${out}/$(basename "${picture}")"
done
rmdir "${shots}"
exit "${status}"
