#!/usr/bin/env bash
# Pictures of a realm's solid blocks placed and hit (the game's --hit-view, src/vodes/dbg/smash_view.c)
#   bash bsh/tool.sh view_hits [--seed <n>] [--out <folder>] [--nobuild]
#   - the floor, fading in, placed, hit twice, breaking: <folder>/<n>_<picture>.png (out/hits, seed 1)
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/pictures.sh
pictures_begin out/hits "$@"
pictures_run hits --hit-view "${shots}" --autostart --tiny --nohud --nouis
