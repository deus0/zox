#!/usr/bin/env bash
# An item to look at and what's wrong with it, from its name or its graph's file
#   bash bsh/tool.sh view_item <name or file>[,more] [--write <file or folder>] [--seed <n>] [--out <folder>] [--build] [--nobuild]
#   - <folder>/<name>.png (out/view_item): as view_block's, its icon in place of the floor
#   - an item's name takes a whole realm, a minute; a file's seconds
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/model_sheet.sh
model_sheet_begin out/view_item "item" "$@"
model_sheet_show --model-sheet-items
