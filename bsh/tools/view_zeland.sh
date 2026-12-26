#!/usr/bin/env bash
# Pictures of zeland from four places, with neither, one and both of Colour Grading and Pixelation (the game's --zeland-looks,
#   gam/zeland/dbg/looks.c)
#   bash bsh/tool.sh view_zeland [--seed <n>] [--out <folder>] [--nobuild]
#   - as it's played, over the island, by a rock, down at the ground: <folder>/<n>_<view>_<look>.png (out/zeland, seed 1),
#     and each look's frame time
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/pictures.sh
pictures_game=zeland
pictures_begin out/zeland "$@"
pictures_run looks --zeland-looks "${shots}" --autostart --novsync --nohud --nouis --window 1920x1080
