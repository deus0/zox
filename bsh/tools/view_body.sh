#!/usr/bin/env bash
# A body and how near it is to a mesh: its layers side by side, its outline on the mesh's, and a score from each side. All of it is in every picture
#   bash bsh/tool.sh view_body <body.graph> [--over <mesh.obj>] [--pose "<pin>=<value> .."] [--depth <n>] [--angles <a,b,..>] [--size <w>x<h>] [--camera <middle>,<high>,<down>]
#        [--wear <graph>].. [--skin <rrggbb>] [--tall <n>] [--out <folder>] [--bust] [--each] [--voxels] [--only <layers|outline|edges|score|quality|turn>]
#   - <out>/<body>_layers.png: bones, muscles, fat and skin across, and the mesh, an angle a row. The first three files its graph runs are its bones, muscles
#     and fat, each layer is all of it up to there
#   - <out>/<body>_outline.png: flat, black where both are, ours blue, the mesh orange, and how wide it is at neck, waist, hips, thigh, knee, calf and ankle, on both
#   - edges, only when asked for: how far its left and right edge and half the gap between its legs are from its middle, up its height, and how far each sticks out past the mesh's
#   - the score, a line a side: how far its surface is from the mesh's in hundredths of its height, how much of it is within half of one, how much faces the same way
#   - quality, only when asked for: how clean its form is beside the mesh's, whatever shape either is. <out>/<body>_quality.png, a side a row: both as clay, then both by their lumps, red, with a
#     dot where an outline changes the way it bends
#   - turn, only when asked for: <out>/<body>_turn.mp4, it turns as its muscles, fat, skin and what it wears come over its bones, each finer than the one before
#   - --wear hair_long.graph: over its skin, a layer each in a turn, all of them in a picture
#   - --wear eve_turn.voxels: in a turn, the last of its layers: a body the game dressed, as view_character --turn writes it, named by its file. It is as fine as it was written
#   - --bust: a turn of its head, neck and the tops of its shoulders alone, as a sculpt is shown, <out>/<body>_bust.mp4
#   - --each: a turn a depth, all its layers at that one, <out>/<body>_turn_<depth>.mp4
#   - --voxels: a turn shows its voxels, as its surface is without steps unless said. For a low one, --depth 5,6,7
#   - --pose: pins of its bones to stand as the mesh does, "arms_out=47 elbow_bend=4". Its files stay as they are
#   - --skin: its clay and the mesh's, grey unless said. --depth 8 unless said, the score is at 7. A turn's is one a layer, 6,7,8, the last for those after
set -euo pipefail
cd "$(dirname "$0")/../.."
body="" over="" pose="" wear=() smooth=(--smooth) each=0 shown=turn depth="" angles=0,45,90,180 size="" camera="" skin=b0afae tall=0.868 out=out/view_body only=""
while [[ $# -gt 0 ]]; do
    case "$1" in
        --over) over="$(realpath -- "$2")"; shift 2 ;;
        --pose) pose="$2"; shift 2 ;;
        --wear) wear+=("$2"); shift 2 ;;
        --depth) depth="$2"; shift 2 ;;
        --angles) angles="$2"; shift 2 ;;
        --size) size="$2"; shift 2 ;;
        --camera) camera="$2"; shift 2 ;;
        --skin) skin="$2"; shift 2 ;;
        --tall) tall="$2"; shift 2 ;;
        --out) out="$2"; shift 2 ;;
        --only) only="$2"; shift 2 ;;
        --voxels) smooth=(); shift ;;
        --each) each=1; shift ;;
        --bust) shown=bust; shift ;;
        --*) echo "!! unknown [$1]"; exit 1 ;;
        *) body="$1"; shift ;;
    esac
done
[[ -n "${body}" ]] || { sed -n '2,20s/^# \{0,1\}//p' "$0"; exit 1; }
[[ -f "${body}" ]] || { echo "!! no file [${body}]"; exit 1; }
[[ -z "${only}" || "${only}" =~ ^(layers|outline|edges|score|quality|turn)$ ]] || { echo "!! --only is layers, outline, edges, score, quality or turn"; exit 1; }
[[ -n "${over}" || ! "${only}" =~ ^(outline|edges|score|quality)$ ]] || { echo "!! an outline, edges, a score and quality need --over a mesh"; exit 1; }
name="$(basename "${body%.graph}")"
if [[ "${only}" == turn ]]; then
    [[ "${shown}" != bust ]] || camera="${camera:-0.79,0.23,0}"
    depth="${depth:-6,7,8}" size="${size:-1080x1350}" camera="${camera:-0.49,1.12,3}"
else
    depth="${depth:-8}" size="${size:-450x800}" camera="${camera:-0.45,1.04,0}"
fi
mkdir -p "${out}" tst
out="$(realpath -- "${out}")"
work="$(mktemp -d "${PWD}/tst/view_body.XXXXXX")"
trap 'find "${work}" -mindepth 1 -delete; rmdir "${work}"' EXIT
mkdir "${work}/graphs"
cp -- "$(dirname "${body}")"/*.graph "${work}/graphs/"
graphs="${work}/graphs"
worn=() dressed=()
for file in "${wear[@]}"; do
    [[ -f "${file}" ]] || { echo "!! no file [${file}]"; exit 1; }
    [[ "${file}" != *.voxels ]] || { dressed+=("$(realpath -- "${file}")"); continue; }
    cp -- "${file}" "${graphs}/"
    worn+=("$(basename "${file%.graph}")")
done
mapfile -t runs < <(sed -n 's/^graph file=\([^ ]*\).*/\1/p' "${body}" | head -3)
[[ ${#runs[@]} -eq 3 ]] || { echo "!! [${body}] runs no files of bones, muscles and fat"; exit 1; }
for pin in ${pose}; do
    grep -q " ${pin%%=*}=" "${graphs}/${runs[0]}.graph" || { echo "!! no [${pin%%=*}] in ${runs[0]}.graph"; exit 1; }
    sed -i -E "s/ ${pin%%=*}=[^ ]+/ ${pin}/" "${graphs}/${runs[0]}.graph"
done
sed -i "s/^swatch skin color=.*/swatch skin color=$((0x${skin:0:2})),$((0x${skin:2:2})),$((0x${skin:4:2}))/" "${graphs}"/*.graph
layer() {   # <name> <how many of its files> <what its skin line says more>
    echo "model $1"
    printf 'graph file=%s\n' "${runs[@]:0:$2}"
    echo "skin voxel=bone shade=bone_dark${3:-}"
}
layer bones 1 > "${graphs}/layer_bones.graph"
layer muscles 2 > "${graphs}/layer_muscles.graph"
layer fat 3 " fat=fat fat_shade=fat_dark" > "${graphs}/layer_fat.graph"
cp -- "${graphs}/${name}.graph" "${graphs}/layer_skin.graph"
# what it wears over all of that, one more each time
for kind in "${worn[@]}"; do
    echo "graph file=${kind}" >> "${graphs}/${name}.graph"
    cp -- "${graphs}/${name}.graph" "${graphs}/layer_${kind}.graph"
done
voxels_depth() {   # <a file of voxels>
    local side depth=0
    side="$(head -n 1 "$1" | tr -dc 0-9)"
    while ((side > 1)); do side=$((side / 2)) depth=$((depth + 1)); done
    echo "${depth}"
}
# each drawn by itself, at once
draw() {   # <its folder> <what view_model is told>
    mkdir -p "${work}/$1"
    bash bsh/tools/view_model.sh "${@:2}" --out "${work}/$1" > "${work}/$1.log" 2>&1 || { grep -E "ERROR|!!|error" "${work}/$1.log" | cut -c1-240; return 1; }
}
bash bsh/tools/view_model.sh "${graphs}/layer_bones.graph" --depth 5 --angles 0 --size 60x60 --out "${work}/first" > "${work}/first.log" 2>&1 ||
    { grep -E "ERROR|!!|error" "${work}/first.log" | cut -c1-240; exit 1; }     # builds what draws, once
if [[ "${only}" == turn ]]; then
    IFS=, read -r -a fine <<< "${depth}"
    turn() {   # <its name> <a depth, or one a layer>
        local files=() labels=() at="" kind
        local -a depths
        IFS=, read -r -a depths <<< "$2"
        for kind in bones muscles fat skin "${worn[@]}"; do
            at="${depths[${#files[@]}]:-${at}}"
            files+=("${graphs}/layer_${kind}.graph") labels+=(--label "${kind//_/ }, depth ${at}")
        done
        for kind in "${dressed[@]}"; do
            files+=("${kind}") labels+=(--label "$(basename "${kind//_/ }" .voxels), depth $(voxels_depth "${kind}")")
        done
        draw "$1" "${files[@]}" "${labels[@]}" --layers "${smooth[@]}" --look dark --depth "$2" --size "${size}" --camera "${camera}" --name "$1" || return 1
        mv -- "${work}/$1/$1.mp4" "${out}/"
        echo "> ${out}/$1.mp4"
    }
    if ((each)); then
        for at in "${fine[@]}"; do turn "${name}_${shown}_${at}" "${at}" || exit 1; done
    else
        turn "${name}_${shown}" "${depth}" || exit 1
    fi
    exit
fi
jobs_begun=()
if [[ -z "${only}" || "${only}" == layers ]]; then
    for kind in bones muscles fat skin; do
        draw "${kind}" "${graphs}/layer_${kind}.graph" --smooth --depth "${depth}" --angles "${angles}" --size "${size}" --camera "${camera}" & jobs_begun+=($!)
    done
    [[ -z "${over}" ]] || { draw mesh "${over}" --smooth --depth "${depth}" --angles "${angles}" --size "${size}" --camera "${camera}" --tall "${tall}" --color "${skin}" & jobs_begun+=($!); }
fi
if [[ "${only}" == quality ]]; then
    draw quality "${graphs}/${name}.graph" --over "${over}" --quality --depth "${depth}" --angles "${angles}" --size "${size}" & jobs_begun+=($!)
elif [[ -n "${over}" && "${only}" != layers ]]; then
    spots=()
    for angle in ${angles//,/ }; do spots+=(--spot "side_${angle},0.5,1.04,${angle}"); done
    [[ "${only}" =~ ^(outline|edges)$ ]] || { draw score "${graphs}/${name}.graph" --over "${over}" --smooth --depth 7 --size 300x300 "${spots[@]}" & jobs_begun+=($!); }
    [[ "${only}" == score ]] || { draw outline "${graphs}/${name}.graph" --over "${over}" --silhouette --depth "${depth}" --angles "${angles}" --size "${size}" --camera "${camera}" & jobs_begun+=($!); }
fi
failed=0
for job in "${jobs_begun[@]}"; do wait "${job}" || failed=1; done
((!failed)) || { echo "!! not all of it was drawn"; exit 1; }
font="$(fc-match -f '%{file}' sans:bold 2>/dev/null || true)"
if [[ -d "${work}/skin" ]]; then
    rows=() kinds=(bones muscles fat skin)
    [[ -z "${over}" ]] || kinds+=(mesh)
    for angle in ${angles//,/ }; do
        cells=() turned="$(printf '%03d' "${angle}")"
        for kind in "${kinds[@]}"; do cells+=("${work}/${kind}/"*_"${turned}.png"); done
        row="${work}/row_${turned}.png"
        magick "${cells[@]}" +append +repage "${row}"
        rows+=("${row}")
    done
    magick "${rows[@]}" -append +repage "${out}/${name}_layers.png"
    for i in "${!kinds[@]}"; do
        magick "${out}/${name}_layers.png" ${font:+-font "${font}"} -fill white -undercolor '#00000050' -pointsize $((${size#*x} / 28)) -gravity northwest \
            -annotate "+$((i * ${size%x*} + 12))+10" "${kinds[i]}" "${out}/${name}_layers.png"
    done
    echo "> ${out}/${name}_layers.png"
fi
if [[ "${only}" == edges ]]; then
    sed -n 's/.*: edges from /from /p' "${work}/outline.log"
elif [[ -d "${work}/outline" ]]; then
    views=()
    for angle in ${angles//,/ }; do views+=("${work}/outline/${name}_$(printf '%03d' "${angle}").png"); done
    magick "${views[@]}" +append +repage "${out}/${name}_outline.png"
    grep -E ": from " "${work}/outline.log" | sed 's/.*: from /from /'
    echo "> ${out}/${name}_outline.png"
fi
if [[ -d "${work}/quality" ]]; then
    magick "${work}/quality/"*_quality_*.png -append +repage "${out}/${name}_quality.png"
    sed -n 's/.*: quality \(from\|of\) /\1 /p' "${work}/quality.log"
    echo "> ${out}/${name}_quality.png"
fi
if [[ -d "${work}/score" ]]; then
    sed -n -E 's/.*: side_([0-9]+), off by ([0-9.]+) a place, ([0-9]+) in a hundred within 0.5, ([0-9]+) face.*/score from \1: off by \2, \3 in a hundred within half a hundredth, \4 face the same way/p' "${work}/score.log"
fi
