#!/usr/bin/env bash
# Pictures of zoxel's voxel trees, in a grid a cell a block, each with its size in blocks (the game's --trees,
#   gam/zoxel/trees/dbg/view.c)
#   bash bsh/tool.sh view_voxel_trees [<tree seeds>] [--seed <n>] [--out <folder>] [--nobuild]
#   - tree seeds: up to 6 ("1,2,3,4"), side by side in trees.png, the first from the front and from a corner
#   - --seed: their realm's, its colours
#   - <folder>/<seed>_<picture>.png (out/voxel_trees); its log has each one's voxels, vertices and memory
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/pictures.sh
trees="1,2,3,4"
[[ $# -gt 0 && "$1" != --* ]] && trees="$1" && shift
pictures_begin out/voxel_trees "$@"
pictures_run trees --trees "${seed}:${trees}:${shots}"
