#!/usr/bin/env bash
# A block's graph as the editor draws it, every node, pin, value and link, each step's picture beside its node
#   bash bsh/tool.sh view_block_graph <name or file>[,more] [--seed <n>] [--out <folder>] [--build] [--nobuild]
#   - <folder>/<name>_graph.png (out/view_block); the block itself: view_block
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/model_sheet.sh
model_sheet_begin out/view_block "block" "$@"
model_sheet_graphs
