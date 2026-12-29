#!/usr/bin/env bash
# A realm's kinds of character from four sides, still and walking (the game's --view-character, src/npcs/dbg/view_character.c)
#   bash bsh/tool.sh view_character <kinds> [--gif] [--mp4] [--size <WxH>] [--panel <front|side|back|above>]
#     [--layout <across>x<down>] [--holds <item>] [--builds] [--bare] [--painted] [--joints] [--seed <n>] [--out <folder>] [--nobuild]
#   - kinds: elder, merchant, guard, villager, slime, jelly, ghost, critter or a kind's own name; several: "elder,villager"
#   - always <folder>/<kinds>_idle.png and _walk.png: front, left, back, from above, a row a kind; _walk_strip.png: a step
#     cycle's eight moments from the left (out/view_character, seed 1)
#   - <kinds>.gif and .mp4 (it needs ffmpeg), both unless one's asked for: idle, some steps, idle again, looping
#   - --size: the mp4's, 1280x720 unless said (1080x1080, 1920x1080), the panels laid out to fit; the gif's half that
#   - --panel: the gif and mp4 of that side alone
#   - --layout: each kind's four panels in the clips and pictures, the kinds under each other: 2x2 (square, 1080x1080 unless
#     there's a --size), 4x1, 1x4
#   - --holds: a realm item in the hand in place of the kind's own, by the end of its name (sword)
#   - --crowd <n>: so many (32 at most) of the first kind side by side, each of its own seed, what its genes are in words; no walk or
#     clip: <kinds>_crowd.png, of its front or a --panel
#   - --faces: only their heads, close, <kinds>_faces.png
#   - --res <a>,<b>..: with --crowd, Block Res changed to each while they stand: <kinds>_res<a>.png, and <kinds>_res_strip.png, the change
#   - --from <n>: at Block Res n from the start, to compare one changed to it with
#   - --builds: each kind lean, muscular, average, fat, then muscular and fat
#   - --bare: each body without its clothes too, a row above itself in them
#   - --painted: the skin painted by the bones that move it, blended as they share it
#   - --joints: no still and walk, each body in every way its joints go: <folder>/<body>_joints.png, a row a joint at its worst
#     (what's wrong red, painted by bone, as it looks), and in words what tears or shows through and the angle it begins at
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
bodies=1
joints=0
crowd=0
res=
faces=crowd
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
        --crowd) crowd="${2:-}"; views+=(--view-character-crowd "${crowd}"); shift 2 || exit 1 ;;
        --faces) faces=faces; views+=(--view-character-faces); shift ;;
        --res) res="${2:-}"; views+=(--view-character-res "${res}"); shift 2 || exit 1 ;;
        --from) views+=(--block-res "${2:-}"); shift 2 || exit 1 ;;
        --builds) views+=(--view-character-builds); rows=$((rows * 5)); shift ;;
        --bare) views+=(--view-character-bare); bodies=2; shift ;;
        --painted) views+=(--view-character-painted); shift ;;
        --joints) joints=1; shift ;;
        *) rest+=("$1"); shift ;;
    esac
done
rows=$((rows * bodies))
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
[[ ${#clips[@]} == 0 || "${clips[1]}" =~ ^(front|side|back|above)$ ]] || { echo "!! --panel takes front, side, back or above"; exit 1; }
pictures_clips_check
pictures_begin out/view_character "${rest[@]}"

# what it writes, at a window's size
view_draw() {
    local window="$1"
    shift
    pictures_draw view_character --view-character "${kinds}" --view-character-out "${shots}" --view-character-seed "${seed}" \
        "${views[@]}" "$@" --window "${window}" --nopost --nofades --nohud --noskybox
}

if [[ ${joints} == 1 ]]; then
    pictures_seconds=1800       # (860 poses a body, looked at from six sides)
    view_draw 320x180 --view-character-joints
    found="$(for f in "${shots}"/joint_*_00_rest.png; do [[ -s "${f}" ]] && basename "${f}" _00_rest.png; done)"
    [[ -n "${found}" ]] || { echo "!! no pictures, what there is: ${shots}"; exit 1; }
    while read -r body; do
        labels=()
        for f in "${shots}/${body}"_[0-9][0-9]_*.png; do
            label="${f#"${shots}/${body}"_??_}"
            label="${label%.png}"
            labels+=(-label "${label//_/ }" "${f}")
        done
        magick montage "${labels[@]}" -tile 2x -geometry 900x+6+6 -background "#303030" -fill white "${out}/${body#joint_}_joints.png"
        ls "${out}/${body#joint_}_joints.png"
    done <<< "${found}"
    rm "${shots:?}"/*.png
    rmdir "${shots}"
    exit 0
fi

name="${out}/${kinds//,/_}"
if [[ ${crowd} != 0 ]]; then
    [[ "${crowd}" =~ ^[0-9]+$ ]] || { echo "!! --crowd takes how many"; exit 1; }
    [[ -z "${res}" || "${res}" =~ ^[1-6](,[1-6])*$ ]] || { echo "!! --res takes Block Res, 1 to 6: 5,3"; exit 1; }
    side="${clips[1]:-front}"
    [[ "${side}" == front ]] && side= || side="_${side}"
    view_draw "${size}" "${clips[@]}"
    [[ -s "${shots}/idle.bmp" ]] || { echo "!! no picture, what there is: ${shots}"; exit 1; }
    magick "${shots}/idle.bmp" "${name}_${faces}${side}.png"
    for f in "${shots}"/res_*.bmp; do
        [[ -s "${f}" ]] || continue
        to="$(basename "${f}" .bmp)"
        magick "${f}" "${name}_${to/_/}${side}.png"
    done
    [[ -z "${res}" ]] || magick montage "${shots}"/frame_*.bmp -tile 8x -geometry 480x+2+2 "${name}_res_strip${side}.png"
    rm "${shots:?}"/*.bmp
    rmdir "${shots}"
    ls "${name}_"*"${side}.png"
    exit 0
fi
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
pictures_clips "${name}"
rm "${shots:?}"/*.bmp
rmdir "${shots}"
ls "${name}"[._]*
