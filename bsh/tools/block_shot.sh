#!/usr/bin/env bash
# Pictures of a realm's blocks in a world (the game's --block-shot, src/vodes/dbg/block_shot.c)
#   bash bsh/tool.sh block_shot <names> [--use] [--seed <n>] [--out <folder>] [--nobuild]
#   - names: a list, "stalks,debris": taken in turn over a patch; <folder>/<n>_<names>.png (out/block_shot, seed 1)
#   - --use: one of each, used as a player does (a chest or door opens): _1 before, _2 half way, _3 after
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/pictures.sh
[[ $# -gt 0 && "$1" != --* ]] || { echo "!! which blocks? bash bsh/tool.sh block_shot stalks,debris"; exit 1; }
names="$1"
shift
use=""
[[ "${1:-}" == "--use" ]] && use=":use" && shift
pictures_begin out/block_shot "$@"
pictures_run block_shot --block-shot "${shots}:${names}${use}" --autostart --tiny --nohud
