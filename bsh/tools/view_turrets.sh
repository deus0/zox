#!/usr/bin/env bash
# Pictures of turrets on a floor, a wall and a ceiling, resting and aiming (--turret-view, src/turrets/dbg/turret_view.c)
#   bash bsh/tool.sh view_turrets [--seed <n>] [--out <folder>] [--nobuild]
#   - <folder>/<n>_frame_<nnn>.png (out/turrets, seed 1), and a strip of them, <folder>/<n>_strip.png
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/pictures.sh
pictures_game="${pictures_game:-voxels}"
pictures_begin out/turrets "$@"
pictures_run turrets --turret-view "${shots}" --nohud --nouis
if command -v magick > /dev/null; then
    magick montage "${out}/${seed}"_frame_*[02468]0.png -tile 4x -geometry 640x360+2+2 "${out}/${seed}_strip.png"
fi
