#!/usr/bin/env bash
# What npcs' ai is up to in a town, filmed: the ground painted by its heat (blue where it's cold to walk, orange on roads, nothing where
# nobody can stand) and where each npc goes, live (src/ai/dbg, the gizmos' "Npc Gizmos")
#   bash bsh/tool.sh view_navi [<seconds>] [--beside <critter|monster|villager>] [--by <kind of building>] [--size <WxH>] [--out <folder>]
#     [--seed <n>] [--time <hour>] [--text] [--nobuild]
#   - <folder>/heat_town.mp4: the closest town to the middle of the realm's first region from high above, 20 seconds unless said
#     (out/view_navi, seed 1), and heat_town.png from it
#   - --beside: heat_<kind>.mp4 and .png, along with one of that kind, those on their way somewhere first
#     Over it in words: what it does and why, where to, who it goes round, whom it sees, its home and brain
#   - --text: no film, those words every 2 seconds into heat_<kind>.txt, with --beside. No gpu nor screen
#   - --by: which of its buildings it's round, a shop unless said (view_structure's kinds)
set -euo pipefail
cd "$(dirname "$0")/../.."
seconds=20
by=shop
name=town
out=out/view_navi
seen=(--npcs)
near=6
text=0
rest=()
[[ "${1:-}" =~ ^[0-9]+$ ]] && seconds="$1" && shift
while [[ $# -gt 0 ]]; do
    case "$1" in
        --beside) name="$2"; seen=(--beside "$2"); near=5; shift 2 ;;
        --by) by="$2"; shift 2 ;;
        --text) text=1; shift ;;
        --out) out="$2"; shift 2 ;;
        *) rest+=("$1"); shift ;;
    esac
done
if [[ ${text} == 1 ]]; then
    [[ "${name}" != town ]] || { echo "!! --text says what one is up to: --beside <critter|monster|villager>"; exit 1; }
    bash bsh/tools/view_structure.sh "${by}" --town --live "${seconds}" --panel over --near "${near}" --text --out "${out}" "${seen[@]}" "${rest[@]}"
    mv "${out}/${by}_live.txt" "${out}/heat_${name}.txt"
    ls "${out}/heat_${name}.txt"
    exit 0
fi
bash bsh/tools/view_structure.sh "${by}" --town --live "${seconds}" --panel over --near "${near}" --mp4 --out "${out}" "${seen[@]}" "${rest[@]}"
mv "${out}/${by}_live.mp4" "${out}/heat_${name}.mp4"
ffmpeg -v error -y -ss "$((seconds / 2))" -i "${out}/heat_${name}.mp4" -frames:v 1 "${out}/heat_${name}.png" < /dev/null
ls "${out}/heat_${name}".*
