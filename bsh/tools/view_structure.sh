#!/usr/bin/env bash
# A town's kinds of building from all round and inside, by day and night (the game's --view-structure, src/towns/dbg/view_structure.c)
#   bash bsh/tool.sh view_structure <kinds> [--town] [--time <noon|night|dusk|dawn|hour>] [--day [<seconds>]] [--turn] [--gif] [--mp4]
#     [--live [<seconds>]] [--text] [--npcs] [--beside <critter|monster|villager|a kind's name>] [--panel <views>] [--size <WxH>] [--people] [--character-res <n>] [--software] [--seed <n>] [--out <folder>] [--nobuild]
#   - kinds: hut, cottage, cabin, house, tower, elder, shop, portal; several: "elder,house"
#   - <folder>/<kinds>_<time>.png: front, side, back, above, from the street, then from by the door and the far corner of each storey, a row a
#     kind (out/view_structure, seed 1), noon unless said. --size is a panel's there, 540x450
#   - --day: <kinds>_day.gif and .mp4 in its place, a whole day over it from --time (dawn), 12 seconds unless said, its
#     cameras still; --turn: <kinds>_turn, once round it. Their --size 1280x720, the gif's half that
#   - --live: <kinds>_live, what goes on there from --time on, 20 seconds unless said, its cameras still
#   - --panel: those views alone, a list of front, side, back, above, street, door, corner, and for a second storey door2,
#     corner2, for a cellar the next (door3), and over, its whole town from high above; a clip's are front,door
#   - --npcs: with its people, the ground painted by its heat to them and where each goes (src/ai/dbg); --beside: that too, and
#     its cameras go along with one of a kind (bash bsh/tool.sh view_navi). A kind's own name (eve): its cameras alone, nothing painted
#   - --text: with --beside no picture, what that one's up to in words every 2 seconds, into <kinds>_live.txt. No gpu nor screen
#   - --people: who lives there too, and what's wild round it
#   - --near: chunks of full detail round it, 4 unless said
#   - --character-res: the Character Res setting, 4 unless said
#   - alone on flat ground unless --town: the closest of its kind to the middle of the realm's first region, in its town
#   - drawn on the gpu: --software where there's none, near a minute for one view and minutes for all of them
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/pictures.sh
[[ $# -gt 0 && "$1" != --* ]] || { echo "!! which kinds? bash bsh/tool.sh view_structure elder,house"; exit 1; }
command -v magick > /dev/null || { echo "!! needs imagemagick"; exit 1; }
kinds="$1"
shift
pictures_gpu=1
gif=0
mp4=0
text=0
time=
size=
clip=
panels=
views=(--flatlands)
people=(--nonpcs)
near=4
rest=()
while [[ $# -gt 0 ]]; do
    case "$1" in
        --gif) gif=1; shift ;;
        --mp4) mp4=1; shift ;;
        --text) text=1; shift ;;
        --software) pictures_gpu=0; shift ;;
        --people) people=(); shift ;;
        --town) views=(--view-structure-town); shift ;;
        --time) time="${2:-}"; shift 2 || exit 1 ;;
        --size) size="${2:-}"; shift 2 || exit 1 ;;
        --panel) panels="${2:-}"; shift 2 || exit 1 ;;
        --npcs) people=(--npc-view --npc-range 4); shift ;;
        --beside) people=(--npc-view-beside "${2:-}"); [[ "${2:-}" =~ ^(critter|monster|villager)$ ]] && people=(--npc-view "${people[@]}"); shift 2 || exit 1 ;;
        --near) near="$2"; shift 2 || exit 1 ;;
        --character-res) views+=(--character-res "${2:-}"); shift 2 || exit 1 ;;
        --turn) clip=turn; shift ;;
        --live) clip=live; seconds=20; shift
            [[ "${1:-}" =~ ^[0-9]+$ ]] && seconds="$1" && shift ;;
        --day) clip=day; seconds=12; shift
            [[ "${1:-}" =~ ^[0-9]+$ ]] && seconds="$1" && shift ;;
        *) rest+=("$1"); shift ;;
    esac
done
[[ -n "${time}" ]] || time=$([[ "${clip}" == day ]] && echo dawn || echo noon)
case "${time}" in
    noon) hour=12 ;;
    night) hour=0 ;;
    dusk) hour=17.6 ;;
    dawn) hour=6 ;;
    *) hour="${time}" ;;
esac
[[ "${hour}" =~ ^[0-9]+(\.[0-9]+)?$ ]] || { echo "!! --time takes noon, night, dusk, dawn or an hour"; exit 1; }
[[ -z "${panels}" ]] || views+=(--view-structure-panel "${panels}")
if [[ -n "${clip}" ]]; then
    size="${size:-1280x720}"
    [[ "${clip}" == turn ]] && views+=(--view-structure-turn) || views+=("--view-structure-${clip}" "${seconds}")
else
    size="${size:-540x450}"
fi
pictures_clips_check
[[ ${text} == 0 ]] || people=(--npc-says --headless "${people[@]:1}")      # nothing painted, only said
pictures_seconds=1800
pictures_begin out/view_structure "${rest[@]}"
draw=(--view-structure "${kinds}" --view-structure-out "${shots}" --view-structure-seed "${seed}" --view-structure-time "${hour}" "${views[@]}"
    --window "${size}" --tiny --near "${near}" --far "${near}" --nofades --nohud "${people[@]}")
name="${out}/${kinds//,/_}_${clip:-${time}}"
if [[ ${text} == 1 ]]; then
    mkdir -p "${out}"
    pictures_draw npc "${draw[@]}" | sed -u 's/^.*\[npc\] \{0,1\}//' > "${name}.txt"
    rmdir "${shots}"
    ls "${name}.txt"
    exit 0
fi
pictures_draw view_structure "${draw[@]}"
if [[ -z "${clip}" ]]; then
    [[ -s "${shots}/0_0.bmp" ]] || { echo "!! no pictures, what there is: ${shots}"; exit 1; }
    rows=()
    for ((i = 0; i < 6; i++)); do
        [[ -s "${shots}/${i}_0.bmp" ]] || continue
        rows+=("(")
        for ((k = 0; k < 11; k++)); do      # (a glob has the eleventh before the third)
            [[ -s "${shots}/${i}_${k}.bmp" ]] && rows+=("${shots}/${i}_${k}.bmp")
        done
        rows+=(+append ")")
    done
    magick -background black "${rows[@]}" -append "${name}.png"
else
    [[ -s "${shots}/frame_0009.bmp" ]] || { echo "!! no frames, what there is: ${shots}"; exit 1; }
    pictures_clips "${name}"
fi
rm "${shots:?}"/*.bmp
rmdir "${shots}"
ls "${name}".*
