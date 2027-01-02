#!/usr/bin/env bash
# Any model as pictures, still or turning: lit with soft shadows on a backdrop, or flat black to judge its shape by
#   bash bsh/tool.sh view_model <.graph, .vox, .obj or a block's or item's name>.. [--look <studio|dark|groups>] [--light <studio|game|slopes|sky>] [--grey] [--smooth] [--silhouette] [--post]
#        [--sheet] [--label <text>].. [--lines <n>[,<each>,<unit>]] [--try "<pin> <value> <value>.."].. [--over <graph or .obj file> [--spot <name>,<at>,<tall>,<angle>].. [--quality]] [--color <rrggbb>]
#        [--depth <n>] [--angles <a,b,..>] [--size <w>x<h>] [--camera <middle>,<high>,<down>] [--backdrop <top>,<bottom>]
#        [--turn <seconds>,<fps>] [--layers] [--jobs <n>] [--scale <n>] [--tall <n>] [--seed <n>] [--part <bone>[:left]] [--out <folder>] [--name <name>]
#   - <out>/<model>_<angle>.png each angle (out/view_model). Files are read as they are on disk: a value changed needs no build
#   - --look groups: a body's muscles, fat and bones each in a colour of its own, by the group its graph's lines say, on the dark backdrop
#   - --part upper_arm:left: a grown body's one part, made alone as the game makes it, where it is on the body. :right or none its right, chest and head have no side
#   - --look dark: a dark backdrop, seen level. --grey: no colours, to judge its form
#   - --light game: as the game lights a model, one brightness and its inner corners darker. --light slopes: that and a sun and a fill by how its
#     surface faces. --light sky: those and how much sky each place sees, in place of the corners. studio: all of it with soft shadows
#   - --smooth: a surface through its voxels, as marching cubes make one, with no steps
#   - --silhouette: flat black, 0 45 90 180 degrees in a row, a model a row at one scale, <out>/<name>.png. --over: another's outline on each
#   - --post: to show it: a turn of 8 seconds at 60 frames, 1080x1350, and stills 2160 high from four sides, its finest
#   - --sheet: the views in one picture too, a model a row, its --label (its name) on it
#   - --lines 0.25,50,cm: a thin line behind it each quarter of its cube up from the floor, in a sheet "50 cm", "100 cm"; it needs --camera
#   - --try "shoulders 1.2 1.4 1.6": each model again with each value of that pin, on the first line that has it ("chest.width 0.4,0.5" on
#     the first line on=chest). Two --try change together, value by value
#   - --turn 8,60: a turn, <out>/<model>.mp4 (ffmpeg). --scale 2 draws at twice the size, scaled down. --jobs 6: so many parts of it at once
#   - --over with a mesh (.obj): it as voxels laid over each model, as high, both see through: ours blue, it orange, grey where both are. Their heads
#     too, <out>/<model>_head_<angle>.png, and how wide and deep each is by height, arms left out
#   - --silhouette with --over a mesh: both flat, black where both are, ours blue, it orange: how much is the same, how far apart their edges are, and neck, waist, hips,
#     thigh, knee, calf and ankle, as wide as each is from each angle and how high
#   - --spot chest,0.74,0.18,0: with --over a mesh, how far its surface lies in front of the mesh's (blue) or behind it (orange) there: the height it looks at and how high
#     the view is, of the model's height, and the angle. <out>/<model>_spot_<name>.png, ours and the mesh beside it, and a grid of it in hundredths of its height
#   - --quality: with --over a mesh, how clean each one's form is, whatever its shape: how calm its surface is and how its outline flows, <out>/<model>_quality_<angle>.png
#   - --layers: its files are the layers of one thing, each growing over the last from the feet up as it turns, the last for a whole turn more,
#     its --label in a corner: <out>/<name>.mp4. --depth 5,6,7,8 then is one a layer, the last for those after
#   - --camera 0.48,1.12,5: the height it's seen at and how high the picture is, of the model's cube, and degrees looked down. Without, all of
#     each fits, so give it to compare sizes
#   - a mesh (.obj) is drawn in the same light, its front to +z. It stands as high as a person's graph, --tall 0.868 of the cube, and beside graphs one camera sees
#     them all
#   - --color: a block's colour where its graph names a fill of its realm's, or a mesh's (grey without)
#   - drawn by the cpu, no gpu nor display. Depth 6 (silhouettes) or 7, 9 at most; a .vox file has its own
set -euo pipefail
cd "$(dirname "$0")/../.."
files=() depths=() spots=() tries=() labels=() texts=() over="" look=plain depth="" angles="0,45,90,180" size="" backdrop="" turn="" scale=1 seed=1 out=out/view_model name=models
part="" light=0 camera="" lines="" jobs=6 color="" sheet=0 tall=0.868 smooth=0 shapes=0 quality=0 post=0 layers=0 all=("$@")
while [[ $# -gt 0 ]]; do
    case "$1" in
        --look)
            case "$2" in
                studio) ;;
                dark) backdrop=23262e,33363f; camera="${camera:-0,0,0}" ;;
                groups) look=groups backdrop=23262e,33363f; camera="${camera:-0,0,0}" ;;
                *) echo "!! a look is studio, dark or groups"; exit 1 ;;
            esac
            shift 2 ;;
        --silhouette) look=silhouette; shift ;;
        --grey) look=grey; shift ;;
        --light)
            case "$2" in
                studio) light=0 ;;
                game) light=1 ;;
                slopes) light=2 ;;
                sky) light=3 ;;
                *) echo "!! a light is studio, game, slopes or sky"; exit 1 ;;
            esac
            shift 2 ;;
        --smooth) smooth=1; shift ;;
        --quality) quality=1 smooth=1; shift ;;
        --post) post=1; shift ;;
        --sheet) sheet=1; shift ;;
        --layers) layers=1; shift ;;
        --label) texts+=("$2"); shift 2 ;;
        --spot) spots+=("$2"); shift 2 ;;
        --over) over="$(realpath -- "$2")"; shift 2 ;;
        --try) tries+=("$2"); shift 2 ;;
        --depth) depth="$2"; shift 2 ;;
        --angles) angles="$2"; shift 2 ;;
        --size) size="$2"; shift 2 ;;
        --backdrop) backdrop="$2"; shift 2 ;;
        --turn) turn="$2"; shift 2 ;;
        --jobs) jobs="$2"; shift 2 ;;
        --tall) tall="$2"; shift 2 ;;
        --scale) scale="$2"; shift 2 ;;
        --camera) camera="$2"; shift 2 ;;
        --lines) lines="$2"; shift 2 ;;
        --color) color="$2"; shift 2 ;;
        --seed) seed="$2"; shift 2 ;;
        --part) part="$2"; shift 2 ;;
        --out) out="$2"; shift 2 ;;
        --name) name="$2"; shift 2 ;;
        --*) echo "!! unknown [$1]"; exit 1 ;;
        *) files+=("$1"); shift ;;
    esac
done
[[ ${#files[@]} -gt 0 ]] || { sed -n '2,39s/^# \{0,1\}//p' "$0"; exit 1; }
if ((post)); then
    rest=()
    for word in "${all[@]}"; do [[ "${word}" == --post ]] || rest+=("${word}"); done
    bash bsh/tools/view_model.sh --depth 9 --size 1728x2160 "${rest[@]}"
    exec bash bsh/tools/view_model.sh --depth 9 --size 1080x1350 --turn 8,60 "${rest[@]}" --angles ""
fi
if ((layers)); then
    IFS=, read -r -a depths <<< "${depth}"
    depth="${depth%%,*}"
    turn="${turn:-6,60}" angles="" camera="${camera:-0.49,1.12,3}" size="${size:-1080x1350}"
fi
IFS=, read -r lines each unit <<< "${lines}"
[[ -z "${each}" || -n "${camera}" ]] || { echo "!! --lines with their names need a --camera"; exit 1; }
mkdir -p "${out}" tst
out="$(realpath -- "${out}")"
binary=bin/model_picture/model_picture.bin
if [[ ! -x "${binary}" || -n "$(find src -name '*.c' -newer "${binary}" -print -quit)" ]]; then
    echo "> building ${binary}"
    bash bsh/build.sh cube --module models --headless --logs --release --out model_picture > "${out}/build.log" 2>&1 ||
        { grep -E "error" "${out}/build.log" | head -20; exit 1; }
    unlink "${out}/build.log"
fi
work="$(mktemp -d "${PWD}/tst/view_model.XXXXXX")"
trap 'find "${work}" -mindepth 1 -delete; rmdir "${work}"' EXIT
mkdir "${work}/graphs" "${work}/shots" "${work}/named"
# a name is a block's or an item's: its game writes its graph (view_block's)
for i in "${!files[@]}"; do
    file="${files[i]}"
    if [[ ! -f "${file}" ]]; then
        to="${work}/named/${file// /_}.graph"
        bash bsh/tools/view_block.sh "${file}" --write "${to}" --seed "${seed}" --out "${work}/named/block" > "${work}/log" 2>&1 ||
            bash bsh/tools/view_item.sh "${file}" --write "${to}" --seed "${seed}" --out "${work}/named/item" >> "${work}/log" 2>&1 || true
        [[ -f "${to}" ]] || { cat "${work}/log"; echo "!! no file, block or item [${file}]"; exit 1; }
        file="${to}"
    fi
    files[i]="$(realpath -- "${file}")"
done

if [[ ("${over}" == *.obj || " ${files[*]} " == *.obj\ *) && (! -x bin/obj_voxels || bsh/tools/obj_voxels.c -nt bin/obj_voxels) ]]; then
    cc -std=gnu99 -O2 -Wall bsh/tools/obj_voxels.c -o bin/obj_voxels -lm
fi
# a mesh is drawn as voxels too. Beside graphs all are seen by one camera, so their feet and heads line up
[[ ${#files[@]} -lt 2 || " ${files[*]} " != *.obj\ * ]] || camera="${camera:-0.46,1.02,3}"
for i in "${!files[@]}"; do
    [[ "${files[i]}" == *.obj ]] || continue
    depth="${depth:-7}"
    to="${work}/named/$(basename "${files[i]%.obj}").voxels"
    bin/obj_voxels "${files[i]}" $((1 << depth)) "${to}" "${tall}"
    files[i]="${to}"
done
mesh=""
if [[ "${over}" == *.obj ]]; then
    [[ "${look}" != silhouette ]] || { shapes=1 sheet=1 size="${size:-600x960}"; }
    look=over depth="${depth:-8}" mesh="${over}" over="${work}/over.voxels"
    bin/obj_voxels "${mesh}" $((1 << depth)) "${over}"
fi

# a graph with a pin's value another, "chest.width" the first line on=chest with a width. In a graph that has none its first line that runs
# another file's graph gives it
model_with() {
    local file="$1" pin="$2" value="$3" on=""
    [[ "${pin}" == *.* ]] && on="${pin%%.*}" && pin="${pin#*.}"
    local line
    line=$(grep -nE "^[^#]* ${pin}=" "${file}" | { [[ -n "${on}" ]] && grep -E "on=${on}( |$)" || cat; } | sed -n "1s,:.*,,p") || true
    if [[ -z "${line}" && -z "${on}" ]]; then
        line=$(grep -nE "^graph file=" "${file}" | sed -n "1s,:.*,,p") || true
        [[ -z "${line}" ]] || { sed -i -E "${line}s/$/ ${pin}=${value}/" "${file}"; return 0; }
    fi
    [[ -n "${line}" ]] || { echo "!! no [${pin}] in ${file}" >&2; return 1; }
    sed -i -E "${line}s/ ${pin}=[^ ]+/ ${pin}=${value}/" "${file}"
}

figures=()
for file in "${files[@]}"; do
    base="$(basename "${file%.*}")"
    count=1
    [[ ${#tries[@]} -gt 0 ]] && read -r -a first <<< "${tries[0]}" && count=$((${#first[@]} - 1))
    for ((i = 1; i <= count; i++)); do
        # in a folder of its own, with those beside it: a line of it may run one of them
        beside="${work}/graphs/${#figures[@]}" to="${base}.${file##*.}" label="${base}"
        [[ ${#tries[@]} -gt 0 ]] && to="${base}_${i}.${file##*.}"
        to="${beside}/${to}"
        mkdir "${beside}"
        [[ "${file}" != *.graph ]] || cp -- "$(dirname "${file}")"/*.graph "${beside}/"
        cp -- "${file}" "${to}"
        for try in "${tries[@]}"; do
            read -r -a values <<< "${try}"
            model_with "${to}" "${values[0]}" "${values[i]}"
            label+="  ${values[0]} ${values[i]}"
        done
        figures+=("${to}")
        labels+=("${label}")
    done
done
if [[ "${look}" == silhouette ]]; then
    depth="${depth:-6}" size="${size:-300x480}"
else
    depth="${depth:-7}" size="${size:-960x1200}"
fi
width=$((${size%x*} * scale)) height=$((${size#*x} * scale))
request="${work}/request"
{
    printf 'look %s\ndepth %s\nseed %s\nsize %s %s\nout %s\n' "${look}" "${depth}" "${seed}" "${width}" "${height}" "${work}/shots"
    for angle in ${angles//,/ }; do echo "angle ${angle}"; done
    if [[ -n "${backdrop}" ]]; then
        for side in top bottom; do
            c="${backdrop%%,*}" && backdrop="${backdrop#*,}"
            printf '%s %d %d %d\n' "${side}" "0x${c:0:2}" "0x${c:2:2}" "0x${c:4:2}"
        done
    fi
    [[ -z "${camera}" ]] || echo "look_at ${camera//,/ }"
    [[ -z "${color}" ]] || printf 'color %d %d %d\n' "0x${color:0:2}" "0x${color:2:2}" "0x${color:4:2}"
    [[ -z "${lines}" ]] || echo "lines ${lines}"
    ((!smooth)) || echo "smooth 1"
    ((!light)) || echo "light ${light}"
    [[ -z "${part}" ]] || echo "part ${part%%:*} $([[ "${part}" == *:left ]] && echo 1 || echo 0)"
    ((!shapes)) || echo "shapes 1"
    ((!quality)) || echo "quality 1"
    [[ -z "${over}" ]] || echo "over ${over}"
    for spot in "${spots[@]}"; do echo "spot ${spot//,/ }"; done
} > "${request}"
picture() {
    (cd "$(dirname "${binary}")" && nice -n 10 "./$(basename "${binary}")" --model-picture "$1" --nosaves 2>&1) |
        grep -E "\[picture\] .*:|\[picture\] (no|a |\[|couldn)|ERROR" || true
}
if [[ -z "${turn}" ]]; then
    printf 'figure %s\n' "${figures[@]}" >> "${request}"
    picture "${request}"
else
    seconds="${turn%,*}" fps="${turn#*,}"
    frames=$((seconds * fps))
    # a figure's frames from one to before another, cut in parts drawn side by side, each into a film of its own, then put together
    film() {
        local figure="$1" from="$2" to="$3" file="$4" fine="${5:-${depth}}" list="${work}/list" job
        : > "${list}"
        for ((job = 0; job < jobs; job++)); do
            pipe="${work}/frames_${job}" part="${work}/part_${job}"
            [[ -p "${pipe}" ]] || mkfifo "${pipe}"
            # its stills once, not by every part
            grep -v "^angle" "${request}" > "${part}"
            ((job)) || grep "^angle" "${request}" >> "${part}" || true
            printf 'depth %s\nturn %d %d %d\nframes %s\nfigure %s\n' "${fine}" $((from + (to - from) * job / jobs)) $((from + (to - from) * (job + 1) / jobs - 1)) "${frames}" "${pipe}" "${figure}" >> "${part}"
            ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s "${width}x${height}" -r "${fps}" -i "${pipe}" -vf "scale=${size%x*}:${size#*x}:flags=area" \
                -c:v libx264 -crf 14 -preset medium -threads 2 -pix_fmt yuv420p "${work}/part_${job}.mp4" < /dev/null &
            echo "file 'part_${job}.mp4'" >> "${list}"
            picture "${part}" &
        done
        wait
        ffmpeg -loglevel error -y -f concat -safe 0 -i "${list}" -c copy -movflags +faststart "${file}" < /dev/null
        find "${work}" -name 'part_*.mp4' -delete
    }
    if ((layers)); then
        # each is seen for a while alone, then the next comes over it in a second
        each=$((fps * 5 / 2)) last=$((${#figures[@]} - 1)) inputs=() filter="" before=""
        corner="$(fc-match -f '%{file}' sans:bold)"
        for i in "${!figures[@]}"; do
            to=$(((i + 1) * each + fps))
            ((i < last)) || to=$((i * each + fps + frames))
            fine="${depths[i]:-${fine:-${depth}}}"
            film "${figures[i]}" $((i * each)) "${to}" "${work}/layer_${i}.mp4" "${fine}"
            magick -background none -fill '#e8e4da' -font "${corner}" -pointsize $((${size#*x} / 34)) label:"${texts[i]:-${labels[i]}}" "${work}/label_${i}.png"
            inputs+=(-i "${work}/layer_${i}.mp4" -i "${work}/label_${i}.png")
            filter+="[$((i * 2)):v][$((i * 2 + 1)):v]overlay=W/20:H-h-H/24,settb=1/${fps}[l${i}];"
            if ((i)); then
                filter+="[${before}][l${i}]xfade=transition=wipeup:duration=1:offset=$((i * 5 / 2)).$((i % 2 * 5))[x${i}];"
                before="x${i}"
            else
                before="l0"
            fi
        done
        ffmpeg -loglevel error -y "${inputs[@]}" -filter_complex "${filter%;}" -map "[${before}]" -c:v libx264 -crf 16 -preset medium -pix_fmt yuv420p -movflags +faststart \
            "${out}/${name}.mp4" < /dev/null
        echo "> ${out}/${name}.mp4"
    else
        for figure in "${figures[@]}"; do
            base="$(basename "${figure%.*}")"
            began=${SECONDS}
            film "${figure}" 0 "${frames}" "${out}/${base}.mp4"
            echo "> ${out}/${base}.mp4 (${frames} frames in $((SECONDS - began)) s)"
        done
    fi
fi
shopt -s nullglob
shots=("${work}/shots/"*.png)
[[ ${#shots[@]} -gt 0 || -n "${turn}" ]] || { echo "!! no pictures"; exit 1; }
font="$(fc-match -f '%{file}' sans:bold 2>/dev/null || true)"
write() { magick "$1" ${font:+-font "${font}"} "${@:2}" "$1"; }
if [[ "${look}" != silhouette ]]; then
    for shot in "${shots[@]}"; do
        to="$(basename "${shot}")"
        if ((${#spots[@]} || quality)); then cp -- "${shot}" "${out}/${to#*_}"; else magick "${shot}" -filter Box -resize "${size}!" "${out}/${to#*_}"; fi
        echo "> ${out}/${to#*_}"
    done
    ((sheet && ${#shots[@]} && !${#spots[@]} && !quality)) || exit 0
    rows=()
    for ((i = 0; i < ${#figures[@]}; i++)); do
        views=("${work}/shots/$(printf '%02d' $((i + (${#over} > 0))))_"*.png) row="${work}/row_${i}.png"
        ((${#views[@]})) || continue
        magick "${views[@]}" -filter Box -resize "${size}!" +append "${row}"
        write "${row}" -fill '#e8e4da' -undercolor '#00000040' -pointsize $((${size#*x} / 36)) -gravity northwest -annotate +18+16 "${texts[i]:-${labels[i]}}"
        # a line's name just over it, where the camera has it
        for ((n = 0; n < 40 && ${#each} > 0; n++)); do
            IFS=, read -r middle high _ <<< "${camera}"
            y=$(magick xc: -format "%[fx:round(${size#*x} * (0.5 + (${middle} - ${n} * ${lines}) / ${high}))]" info:)
            ((y > ${size#*x} / 12)) || break
            write "${row}" -fill '#a4a8b4' -pointsize $((${size#*x} / 54)) -gravity northwest -annotate "+10+$((y - ${size#*x} / 42))" "$((n * each)) ${unit}"
        done
        rows+=("${row}")
    done
    magick "${rows[@]}" -append "${out}/${name}.png"
    echo "> ${out}/${name}.png"
    exit
fi
rows=()
for ((i = 0; i < ${#shots[@]}; i++)); do
    row="${work}/row_${i}.png"
    cp -- "${shots[i]}" "${row}"
    write "${row}" -gravity South -background '#ececec' -splice 0x26 -fill '#303030' -pointsize 15 -annotate +0+5 "${texts[i]:-${labels[i]}}"
    rows+=("${row}")
done
columns=1
((${#rows[@]} > 3)) && columns=2
montage "${rows[@]}" -tile "${columns}x" -geometry +6+6 -background '#c4c4c4' "${out}/${name}.png"
echo "> ${out}/${name}.png"
