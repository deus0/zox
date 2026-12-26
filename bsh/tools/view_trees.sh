#!/usr/bin/env bash
# Pictures of the low poly trees (the game's --zeland-trees, gam/zeland/dbg/trees.c)
#   bash bsh/tool.sh view_trees [--seed <n>] [--out <folder>] [--nobuild]
#   - each kind small to tall, all of them, zeland's forest and island: <folder>/<n>_<picture>.png (out/trees, seed 1)
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/pictures.sh
pictures_game=zeland
pictures_begin out/trees "$@"
pictures_run trees --zeland-trees "${shots}" --autostart --novsync --nohud --nouis --window 1920x1080
