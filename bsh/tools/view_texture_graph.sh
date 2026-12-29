#!/usr/bin/env bash
# A texture's graph as the editor draws it, every node, pin, value and link
#   bash bsh/tool.sh view_texture_graph <name or file>[,more] [--game <game>] [--seed <n>] [--out <folder>] [--build] [--nobuild]
#   - <folder>/<name>_graph.png (out/view_texture); the texture itself: view_texture
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/texture_sheet.sh
texture_sheet_begin "$@"
status=0
texture_sheet_run --texture-sheet-graphs 1 || status=1
for graph in "${shots}"/*.graph; do
    [[ -s "${graph}" ]] || continue
    name="$(basename "${graph}" .graph)"
    folder="${shots}/run"
    if bash bsh/tools/nodegraph.sh --input "${graph}" --output "${folder}" --preview --seed "${seed}" > "${shots}/log" 2>&1; then
        mv -- "${folder}/nodegraph.png" "${out}/${name}_graph.png" && echo "> ${out}/${name}_graph.png"
    else
        cat "${shots}/log"
        status=1
    fi
    rm -f -- "${graph}" "${shots}/log"
    if [[ -d "${folder}" ]]; then
        find "${folder}" -type f -delete
        find "${folder}" -depth -type d -empty -delete
    fi
done
rmdir "${shots}"
exit "${status}"
