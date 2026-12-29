#!/usr/bin/env bash
# A block to look at and what's wrong with it, from its name or its graph's file
#   bash bsh/tool.sh view_block <name or file>[,more] [--write <file or folder>] [--seed <n>] [--out <folder>] [--build] [--nobuild]
#   - <folder>/<name>.png (out/view_block): from four corners and below, its sides and top, three on a floor, three other seeds
#   - its faults in words, and it fails if there's any
#   - --write: its graph written there (<name>.graph) in the short form instead, one made in code too
#   - --seed: the realm its colours and voxels are from, 1
#   - view_block_graph shows its graph; doc/patterns/blocks.md, how to write one
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/model_sheet.sh
write=
args=()
while [[ $# -gt 0 ]]; do
    if [[ "$1" == "--write" ]]; then
        write="$(realpath -m "${2:?a file or a folder}")"
        shift 2
    else
        args+=("$1")
        shift
    fi
done
model_sheet_begin out/view_block "block" ${args[@]+"${args[@]}"}
if [[ -n "${write}" ]]; then
    model_sheet_lines "${write}"
else
    model_sheet_sheets
fi
