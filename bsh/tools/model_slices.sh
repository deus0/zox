#!/usr/bin/env bash
# The insides of a realm's models: each cut into its slices along an axis, straight from its voxels (the game's
#   --model-slices, src/models/dbg/slices.c)
#   bash bsh/tool.sh model_slices [<names>] [--axis x|y|z] [--res <n>] [--seed <n>] [--out <folder>] [--nobuild]
#   - names: a list, "head,thigh": body parts, items, blocks; "chicken.3" the third of its group. None: lists them all
#   - <folder>/<seed>_<name>_<axis>.png (out/model_slices, seed 1, all three axes)
#   - --res: the Block Res (4), blocks' and bodies' depth, 5 as a player with finer blocks has
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/pictures.sh
names=list
[[ $# -gt 0 && "$1" != --* ]] && names="$1" && shift
axes=xyz
res=()
args=()
while [[ $# -gt 0 ]]; do
    if [[ "$1" == "--axis" ]]; then
        axes="${2:-}"
        [[ "${axes}" =~ ^[xyz]$ ]] || { echo "!! --axis x, y or z"; exit 1; }
        shift 2
    elif [[ "$1" == "--res" ]]; then
        res=(--block-res "${2:?!! --res 1 to 6}")
        shift 2
    else
        args+=("$1")
        shift
    fi
done
pictures_begin out/model_slices "${args[@]}"
# a launch argument's text holds 127 letters (src/_/args ArgText): longer, its folder was cut short and nothing written
if [[ $(printf '%s' "${seed}:${axes}:${names}:${out}" | wc -c) -gt 127 ]]; then
    echo "!! too many names for one run, give it fewer"
    exit 1
fi
if [[ "${names}" == "list" ]]; then
    pictures_run model_slices --model-slices "${seed}:${axes}:list:${out}" "${res[@]}" 2> /dev/null | grep -E '\[model_slices\]|ERROR|!!'
    exit
fi
pictures_run model_slices --model-slices "${seed}:${axes}:${names}:${out}" "${res[@]}"
