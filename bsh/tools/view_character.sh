#!/usr/bin/env bash
# A realm's kinds of character from four sides, still and walking (the game's --view-character, src/npcs/dbg/view_character.c)
#   bash bsh/tool.sh view_character <kinds> [--gif] [--mp4] [--size <WxH>] [--panel <front|side|back|above>]
#     [--layout <across>x<down>] [--holds <item>] [--builds] [--bare] [--painted] [--joints] [--parts] [--turn <seconds>,<fps> [--beside <graph>] [--smooth]] [--character-res <n>] [--studio-light] [--studio-shadows] [--seed <n>] [--out <folder>] [--nobuild]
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
#   - --res <a>,<b>..: with --crowd, Character Res changed to each while they stand: <kinds>_res<a>.png, and <kinds>_res_strip.png, the change
#   - --builds: each kind lean, muscular, average, fat, then muscular and fat
#   - --bare: each body without its clothes too, a row above itself in them
#   - --painted: the skin painted by the bones that move it, blended as they share it
#   - --joints: no still and walk, each body in every way its joints go: <folder>/<body>_joints.png, a row a joint at its worst
#     (what's wrong red, painted by bone, as it looks), and in words what tears or shows through and the angle it begins at
#   - --parts: <kinds>_parts.png alone, the kind with its Parts window open beside it
#   - --turn 6,30: <kinds>_turn.mp4, the kind turning once round, as the game draws it and beside it the same body, as the game put it together from its parts, in
#     view_model's light. --beside eve.graph: the whole body that graph grows too, never cut, as fine. <kinds>_turn.png: from four sides. --smooth: the last two as marching
#     cubes make a surface, else their voxels. <kinds>_turn.voxels: that body, for view_body --wear
#   - --character-res: the Character Res setting, 4 unless said, 7 at most: a body is finer with it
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
parts=0
turn=
beside=
smooth=()
fine=()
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
        --builds) views+=(--view-character-builds); rows=$((rows * 5)); shift ;;
        --bare) views+=(--view-character-bare); bodies=2; shift ;;
        --painted) views+=(--view-character-painted); shift ;;
        --studio-light|--nostudiolight|--studio-shadows|--smooth-models) views+=("$1"); shift ;;
        --joints) joints=1; shift ;;
        --parts) parts=1; shift ;;
        --turn) turn="${2:-}"; shift 2 || exit 1 ;;
        --beside) beside="${2:-}"; shift 2 || exit 1 ;;
        --smooth) smooth=(--smooth); shift ;;
        --character-res) fine=(--character-res "${2:-}"); shift 2 || exit 1 ;;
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
        "${views[@]}" "${fine[@]}" "$@" --window "${window}" --nopost --nofades --nohud --noskybox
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

if [[ -n "${turn}" ]]; then
    [[ "${turn}" =~ ^[0-9]+,[0-9]+$ ]] || { echo "!! --turn takes seconds and frames a second: 6,30"; exit 1; }
    [[ -z "${beside}" || -f "${beside}" ]] || { echo "!! no file [${beside}]"; exit 1; }
    name="${out}/${kinds//,/_}_turn"
    fps="${turn#*,}"
    frames=$((${turn%,*} * fps))
    panel=600x900
    view_draw "${panel}" --view-character-turn "${frames}"
    body="$(find "${shots}" -name '*.voxels' -print -quit)"
    [[ -s "${body}" && -s "${shots}/$(printf 'frame_%04i.bmp' $((frames - 1)))" ]] || { echo "!! no turn, what there is: ${shots}"; exit 1; }
    mv -- "${body}" "${shots}/parts.voxels"
    side="$(head -n 1 "${shots}/parts.voxels" | tr -dc '0-9')" depth=0
    while ((1 << depth < side)); do depth=$((depth + 1)); done
    # the same camera and backdrop as the game's (view_character_turn_*)
    clay() { bash bsh/tools/view_model.sh "$1" "${smooth[@]}" --depth "${depth}" --turn "${turn}" --angles "" --size "${panel}" --camera 0.45,1.04,3 --backdrop 767e88,767e88 --out "${shots}/$2"; }
    films=(-framerate "${fps}" -i "${shots}/frame_%04d.bmp") labels=("in the game")
    clay "${shots}/parts.voxels" cut || exit 1
    films+=(-i "${shots}/cut/parts.mp4") labels+=("its parts, our light")
    if [[ -n "${beside}" ]]; then
        clay "${beside}" whole || exit 1
        films+=(-i "${shots}/whole/$(basename "${beside%.graph}").mp4") labels+=("whole, our light")
    fi
    count=${#labels[@]} joined=""
    for i in "${!labels[@]}"; do
        magick -background none -fill '#e8e4da' -font "$(fc-match -f '%{file}' sans:bold)" -pointsize 24 label:"${labels[i]}" "${shots}/label_${i}.png"
        films+=(-i "${shots}/label_${i}.png")
        joined+="[${i}:v]scale=${panel/x/:}:flags=area,setsar=1[v${i}];[v${i}][$((count + i)):v]overlay=20:H-h-20[p${i}];"
    done
    for i in "${!labels[@]}"; do joined+="[p${i}]"; done
    ffmpeg -loglevel error -y "${films[@]}" -filter_complex "${joined}hstack=inputs=${count}[all]" -map "[all]" -frames:v "${frames}" -c:v libx264 -crf 16 -pix_fmt yuv420p \
        -movflags +faststart "${name}.mp4" < /dev/null || exit 1
    rows=()
    for eighth in 0 1 2 4; do
        ffmpeg -loglevel error -y -i "${name}.mp4" -vf "select=eq(n\,$((frames * eighth / 8)))" -frames:v 1 "${shots}/side_${eighth}.png" < /dev/null
        rows+=("${shots}/side_${eighth}.png")
    done
    magick montage "${rows[@]}" -tile 2x -geometry +0+0 "${name}.png"
    mv -- "${shots}/parts.voxels" "${name}.voxels"
    find "${shots}" -mindepth 1 -delete
    rmdir "${shots}"
    ls "${name}".*
    exit 0
fi

if [[ ${parts} == 1 ]]; then
    pictures_draw view_character --view-character "${kinds}" --view-character-out "${shots}" --view-character-seed "${seed}" \
        --view-character-parts "${fine[@]}" --window 1280x720 --nopost --nofades --noskybox
    [[ -s "${shots}/parts.bmp" ]] || { echo "!! no picture, what there is: ${shots}"; exit 1; }
    magick "${shots}/parts.bmp" "${out}/${kinds//,/_}_parts.png"
    rm "${shots:?}"/*.bmp
    rmdir "${shots}"
    ls "${out}/${kinds//,/_}_parts.png"
    exit 0
fi

name="${out}/${kinds//,/_}"
if [[ ${crowd} != 0 ]]; then
    [[ "${crowd}" =~ ^[0-9]+$ ]] || { echo "!! --crowd takes how many"; exit 1; }
    [[ -z "${res}" || "${res}" =~ ^[1-7](,[1-7])*$ ]] || { echo "!! --res takes Character Res, 1 to 7: 5,3"; exit 1; }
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
