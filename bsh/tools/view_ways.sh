#!/usr/bin/env bash
# Villagers on their way past each other, by each way of steering there is, filmed side by side (the game's --view-ways,
#  src/npcs/dbg/view_ways.c)
#   bash bsh/tool.sh view_ways <scene>[,more] [--fps <30|60>] [--size <WxH>] [--game <name>] [--seed <n>] [--out <folder>] [--nobuild]
#   - scenes: street, doorway (two meet in it), stood (one stands in it a while), post, wall; or all
#   - from the left: straight at the next point as they do, going round what's in the way, by a brain
#   - <folder>/<scene>.mp4 (it needs ffmpeg), _strip.png: six moments of it, .txt: who got there, how long, how long they
#     touched (out/view_ways, seed 1)
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/pictures.sh
all=street,doorway,stood,post,wall
[[ $# -gt 0 && "$1" != --* ]] || { echo "!! which scenes? ${all}"; exit 1; }
command -v magick > /dev/null && command -v ffmpeg > /dev/null || { echo "!! needs imagemagick and ffmpeg"; exit 1; }
scenes="$1"
[[ "${scenes}" == "all" ]] && scenes="${all}"
shift
for scene in ${scenes//,/ }; do
    [[ ",${all}," == *",${scene},"* ]] || { echo "!! no scene [${scene}], there's ${all}"; exit 1; }
done
fps=30
size=1440x640
rest=()
while [[ $# -gt 0 ]]; do
    case "$1" in
        --fps) fps="${2:-}"; shift 2 || exit 1 ;;
        --size) size="${2:-}"; shift 2 || exit 1 ;;
        --game) pictures_game="${2:-}"; shift 2 || exit 1 ;;
        *) rest+=("$1"); shift ;;
    esac
done
[[ "${fps}" =~ ^[1-9][0-9]*$ ]] || { echo "!! --fps takes a number"; exit 1; }
[[ "${size}" =~ ^[0-9]*[02468]x[0-9]*[02468]$ ]] || { echo "!! --size takes WxH, both even"; exit 1; }
pictures_begin out/view_ways "${rest[@]}"
for scene in ${scenes//,/ }; do
    name="${out}/${scene}"
    pictures_draw view_ways --view-ways "${scene}" --view-ways-out "${shots}" --view-ways-seed "${seed}" --view-ways-fps "${fps}" \
        --window "${size}" --nopost --nofades --nohud --noskybox | tee "${shots}/numbers.txt"
    build=0
    frames=("${shots}"/frame_*.bmp)
    if [[ ${#frames[@]} -lt 30 ]]; then
        echo "!! no pictures of [${scene}], what there is: ${shots}"
        exit 1
    fi
    sed 's/^.*\[view_ways\] //' "${shots}/numbers.txt" > "${name}.txt"
    label="drawtext=fontcolor=white:fontsize=h/24:borderw=2:y=h/40"
    ffmpeg -v error -y -framerate "${fps}" -i "${shots}/frame_%04d.bmp" \
        -vf "${label}:x=w/6-tw/2:text=straight,${label}:x=w/2-tw/2:text=round,${label}:x=w*5/6-tw/2:text=brain" -c:v libx264 -crf 18 -preset slow -pix_fmt yuv420p \
        -movflags +faststart "${name}.mp4" < /dev/null
    picked=()
    for ((i = 1; i <= 6; i++)); do
        picked+=("${frames[$((i * (${#frames[@]} - 1) / 7))]}")
    done
    magick montage "${picked[@]}" -tile 2x3 -geometry "50%x50%+2+2" "${name}_strip.png"
    rm "${shots:?}"/*.bmp "${shots:?}/numbers.txt"
    ls "${name}"[._]*
done
rmdir "${shots}"
