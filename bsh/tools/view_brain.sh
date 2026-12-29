#!/usr/bin/env bash
# A brain as it runs, in the node graph window (the game's --view-brain, src/editor/brains/dbg/watch.c)
#   bash bsh/tool.sh view_brain <file.brain> [--out <folder>] [--nobuild]     its pictures, where the file says
#   bash bsh/tool.sh view_brain <file.brain> --open [--nobuild]               the game's own window, to look into and edit it
#   - the file: lines of a brain's text (doc/engine/tools.md#brain). For it, "show pick 5", "show shot <name>", "show clip 90"
#   - pictures: <folder>/<name>.png, and a clip as <folder>/<the file's name>.gif (out/brains)
#   - its frames are kept in tst/ till they're one, not in /tmp: that can be the memory
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/pictures.sh
(($# > 0)) && [[ -f "$1" ]] || { sed -n '2,8p' "$0"; exit 2; }
file=$(realpath -- "$1")
shift
open=0
args=()
for arg in "$@"; do
    if [[ "$arg" == --open ]]; then open=1; else args+=("$arg"); fi
done
mkdir -p tst/brains
export TMPDIR="$PWD/tst/brains"
pictures_begin out/brains "${args[@]}"
if ((open)); then
    rmdir "${shots}"
    if ((build)); then
        bash bsh/build.sh "${zox_game_name}" --debug --logs > /dev/null || { echo "!! build failed"; exit 1; }
    fi
    bin=$(ls -t bin/"${zox_game_name}"_*_dev/"${zox_game_name}"-dev"${host_exe:-.bin}" 2>/dev/null | head -1)
    cd "$(dirname "${bin}")" && exec "./$(basename "${bin}")" --nosaves --view-brain "${file}"
fi
pictures_draw brain --view-brain "${file}" --view-brain-out "${shots}"
if [[ -s "${shots}/frame_0001.bmp" ]]; then
    magick -delay 5 -loop 0 "${shots}"/frame_*[02468].bmp -resize 960x -layers optimize "${out}/$(basename "${file}" .brain).gif"
    find "${shots}" -maxdepth 1 -name 'frame_*.bmp' -delete
fi
for shot in "${shots}"/*.bmp; do
    [[ -s "${shot}" ]] || continue
    magick "${shot}" "${out}/$(basename "${shot}" .bmp).png" && unlink "${shot}"
done
rmdir "${shots}"
ls "${out}"
