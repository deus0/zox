#!/usr/bin/env bash
# A realm's kinds of character from four sides, still and walking (the game's --view-character, src/npcs/dbg/view_character.c)
#   bash bsh/tool.sh view_character <kinds> [--gif] [--mp4] [--size <WxH>] [--panel <front|side|back|above>]
#     [--layout <across>x<down>] [--holds <item>] [--builds] [--seed <n>] [--out <folder>] [--nobuild]
#   - kinds: elder, merchant, guard, villager, slime, ghost, critter or a kind's own name; several: "elder,villager"
#   - always <folder>/<kinds>_idle.png and _walk.png: front, left, back, from above, a row a kind; _walk_strip.png: a step
#     cycle's eight moments from the left (out/view_character, seed 1)
#   - <kinds>.gif and .mp4 (it needs ffmpeg), both unless one's asked for: idle, some steps, idle again, looping
#   - --size: the mp4's, 1280x720 unless said (1080x1080, 1920x1080), the panels laid out to fit; the gif's half that
#   - --panel: the gif and mp4 of that side alone
#   - --layout: each kind's four panels in the clips and pictures, the kinds under each other: 2x2 (square, 1080x1080 unless
#     there's a --size), 4x1, 1x4
#   - --holds: a realm item in the hand in place of the kind's own, by the end of its name (sword)
#   - --builds: each kind lean, muscular, average, fat, then muscular and fat
#   - pictures compare with any other's of a kind as many blocks tall
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/pictures.sh
[[ $# -gt 0 && "$1" != --* ]] || { echo "!! which kinds? bash bsh/tool.sh view_character elder,villager"; exit 1; }
command -v magick > /dev/null || { echo "!! needs imagemagick"; exit 1; }
kinds="$1"
shift
commas="${kinds//[^,]/}"
rows=$((${#commas} + 1))
size=
layout=
gif=0
mp4=0
views=()
clips=()
rest=()
while [[ $# -gt 0 ]]; do
    case "$1" in
        --gif) gif=1; shift ;;
        --mp4) mp4=1; shift ;;
        --size) size="${2:-}"; shift 2 || exit 1 ;;
        --layout) layout="${2:-}"; shift 2 || exit 1 ;;
        --panel) clips=(--view-character-panel "${2:-}"); shift 2 || exit 1 ;;
        --holds) views+=(--view-character-holds "${2:-}"); shift 2 || exit 1 ;;
        --builds) views+=(--view-character-builds); rows=$((rows * 5)); shift ;;
        *) rest+=("$1"); shift ;;
    esac
done
across=4
down=1
if [[ -n "${layout}" ]]; then
    [[ "${layout}" =~ ^(4x1|2x2|1x4)$ ]] || { echo "!! --layout takes four panels: 2x2, 4x1 or 1x4"; exit 1; }
    [[ ${#clips[@]} == 0 ]] || { echo "!! --layout is for all four panels, --panel for one"; exit 1; }
    across="${layout%x*}"
    down="${layout#*x}"
    views+=(--view-character-layout "${layout}")
    [[ -n "${size}" || "${layout}" != "2x2" ]] || size=1080x1080
fi
size="${size:-1280x720}"
[[ "${size}" =~ ^[0-9]*[02468]x[0-9]*[02468]$ ]] || { echo "!! --size takes WxH, both even"; exit 1; }
[[ ${#clips[@]} == 0 || "${clips[1]}" =~ ^(front|side|back|above)$ ]] || { echo "!! --panel takes front, side, back or above"; exit 1; }
[[ ${gif} == 0 && ${mp4} == 0 ]] && gif=1 && mp4=1
if [[ ${mp4} == 1 ]] && ! command -v ffmpeg > /dev/null; then
    echo "> no ffmpeg, so no mp4"
    mp4=0
fi
pictures_begin out/view_character "${rest[@]}"

# what it writes, at a window's size
view_draw() {
    local window="$1"
    shift
    pictures_draw view_character --view-character "${kinds}" --view-character-out "${shots}" --view-character-seed "${seed}" \
        "${views[@]}" "$@" --window "${window}" --nopost --nofades --nohud --noskybox
}

name="${out}/${kinds//,/_}"
panel=540
view_draw "$((panel * across))x$((panel * down * rows))"
if [[ ! -s "${shots}/walk_7.bmp" ]]; then
    echo "!! no pictures, what there is: ${shots}"
    exit 1
fi
magick "${shots}/idle.bmp" "${name}_idle.png"
magick "${shots}/walk_2.bmp" "${name}_walk.png"
# its left alone, the second of a kind's panels
side="$((panel * 3 / 5))x$((panel))"
strips=()
for ((i = 0; i < rows; i++)); do
    strips+=("(" "${shots}/walk_[0-7].bmp" -crop "${side}+$((panel * (1 % across) + panel / 5))+$((panel * (i * down + 1 / across)))" +repage +append ")")
done
magick "${strips[@]}" -append "${name}_walk_strip.png"
if [[ ${gif} == 1 || ${mp4} == 1 ]]; then
    build=0
    view_draw "${size}" --view-character-frames "${clips[@]}"
fi
if [[ ${gif} == 1 ]]; then      # every other frame
    magick -delay 7 -loop 0 "${shots}"/frame_*[02468].bmp -resize 50% -layers optimize "${name}.gif"
fi
if [[ ${mp4} == 1 ]]; then
    ffmpeg -v error -y -framerate 30 -i "${shots}/frame_%04d.bmp" -c:v libx264 -crf 16 -preset slow -pix_fmt yuv420p \
        -movflags +faststart "${name}.mp4" < /dev/null
fi
rm "${shots:?}"/*.bmp
rmdir "${shots}"
ls "${name}"[._]*
