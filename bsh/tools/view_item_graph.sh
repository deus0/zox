#!/usr/bin/env bash
# An item's graph as the editor draws it, as view_block_graph's
#   bash bsh/tool.sh view_item_graph <name or file>[,more] [--seed <n>] [--out <folder>] [--build] [--nobuild]
#   - <folder>/<name>_graph.png (out/view_item)
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/model_sheet.sh
model_sheet_begin out/view_item "item" "$@"
model_sheet_graphs --model-sheet-items
