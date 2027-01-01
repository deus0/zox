#!/usr/bin/env bash
# How unlike a model's seeds are, in numbers: 16 builds of a graph, each read, run and meshed by itself, drawn from four sides and measured, no gpu
#   bash bsh/tool.sh model_variety <model>.. [--themes 1,2,3] [--first <seed>] [--name <task>] [--out <folder>] [--against <folder>] [--nobuild]
#   - a model is its name in res/graphs/poly, or its name and values: "crate size=0.8". --graphs <folder> has others
#   - --themes: made again in the colours of each of these realms' themes, 0 none (its own colours, first always)
#   - out/<date>/<task>/: report.md, numbers.tsv, themes.tsv, a sheet a model and theme (front, side, corner and top, the 16 in rows in each) and their
#     outlines, <model>_pairs.tsv each two of them
#   - --against: an earlier run's folder, its numbers beside these
#   - what the numbers are, and what's weak: doc/modules/builder.md. It ends with 1 if one isn't built or isn't the same again
set -euo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/host.sh
models=() themes=0 first=1 name=model_variety out="" against="" build=1 folders=(res/graphs/poly)
while [[ $# -gt 0 ]]; do
    case "$1" in
        --themes) themes="0,$2"; shift 2 ;;
        --first) first="$2"; shift 2 ;;
        --name) name="$2"; shift 2 ;;
        --out) out="$2"; shift 2 ;;
        --against) against="$(realpath -- "$2")"; shift 2 ;;
        --graphs) folders=("$2" "${folders[@]}"); shift 2 ;;
        --nobuild) build=0; shift ;;
        --*) echo "!! unknown [$1]"; exit 1 ;;
        *) models+=("$1"); shift ;;
    esac
done
((${#models[@]})) || { sed -n '2,10s/^# \{0,1\}//p' "$0"; exit 1; }
out="${out:-out/$(date +%F)/${name}}"
mkdir -p "${out}"
out="$(realpath -- "${out}")"
find "${out}" -maxdepth 1 \( -name '*.tsv' -o -name '*.png' -o -name report.md \) -delete

binary="bin/model_variety/model_variety${host_exe:-.bin}"
if ((build)) && [[ ! -x "${binary}" || -n "$(find src -name '*.c' -newer "${binary}" -print -quit)" ]]; then
    echo "> building ${binary}"
    bash bsh/build.sh cube --module models --headless --logs --release --out model_variety > "${out}/build.log" 2>&1 || { grep -E "error" "${out}/build.log" | head -20; exit 1; }
    rm "${out}/build.log"
fi
request="${out}/request"
{
    echo "out $(host_path "${out}")"
    echo "seeds ${first}"
    for theme in ${themes//,/ }; do echo "theme ${theme}"; done
    for file in res/graphs/textures/*.graph; do echo "graph $(host_path "${PWD}/${file}")"; done
    for model in "${models[@]}"; do
        file=""
        for folder in "${folders[@]}"; do
            [[ -z "${file}" && -f "${folder}/${model%% *}.graph" ]] && file="$(realpath -- "${folder}/${model%% *}.graph")"
        done
        [[ -n "${file}" ]] || { echo "!! no graph [${model%% *}] in ${folders[*]}" >&2; exit 1; }
        echo "graph $(host_path "${file}")"
        echo "model ${model}"
    done
} > "${request}"
printf 'model\ttheme\tmade\tunlike\tidentical\tsame again\tshape\tshape least\tstructure\tsize\trelief\tsurface area\ttriangles\tfirst has\tcolour\tcolour least\toff theme\thues\tcontrast\tfaces on each other\n' > "${out}/numbers.tsv"
printf 'model\tbetween themes\tbetween seeds\n' > "${out}/themes.tsv"
code=0
(cd "$(dirname "${binary}")" && "./${binary##*/}" --model-variety "$(host_path "${request}")" --nosaves > "${out}/log" 2>&1) || code=$?
grep -E "\[variety\]|ERROR" "${out}/log" | sed -E 's/^.*\[variety\]/ /' | head -60 || true
grep -q "\[variety\] done" "${out}/log" || { echo "!! it ended early [${code}], see [${out}/log]"; exit 1; }

# numbers as tables, and what they say of each
awk -F '\t' -v against="${against}" -v first="${first}" '
    function word(shape, relief) { return shape >= 0.1 ? "strong" : shape >= 0.04 || relief >= 0.25 ? "fair" : shape >= 0.01 || relief >= 0.05 ? "weak" : "none" }
    function row(key, i) { return sprintf("| %s | %s | %s | %s | %s | %s | %s | %s | %s |", $1, $3, $4, $7, $9, $10, $11, $8, word($7, $11)) }
    BEGIN {
        if (against) while ((getline line < (against "/numbers.tsv")) > 0) { split(line, f, "\t"); was[f[1], f[2]] = line }
        print "# How unlike seeds " first " to " first + 15 " are\n"
        print "Shape, structure, surface and size are of each two of the sixteen, the mean: 0 the same. Shape is what of their outlines is not shared, each drawn as large; structure the same with"
        print "each as wide and high too, so what is left is no stretch; surface is what lies otherwise inside both outlines; size how much larger.\n"
        print "## Shapes\n\n| model | made | unlike | shape | structure | size | surface | closest two | so |\n|---|---|---|---|---|---|---|---|---|"
    }
    FNR > 1 && $2 == 0 { print row(); order[++count] = $1; now[$1] = $0 }
    FNR > 1 { all[++lines] = $0; bad += $3 < 16 || !$6 }
    END {
        if (against) {
            print "\n## Before and now\n\n| model | unlike | shape | structure | surface | colour |\n|---|---|---|---|---|---|"
            for (i = 1; i <= count; i++) if ((order[i], 0) in was) {
                split(was[order[i], 0], a, "\t"); split(now[order[i]], b, "\t")
                printf "| %s | %s to %s | %s to **%s** | %s to **%s** | %s to **%s** | %s to **%s** |\n", order[i], a[4], b[4], a[7], b[7], a[9], b[9], a[11], b[11], a[15], b[15]
            }
        }
        print "\n## Colours\n\nDistances are OKLab: 0.02 can just be told apart. Theme 0 is no theme.\n\n| model | theme | seeds apart | closest two | off its theme | hues | contrast |\n|---|---|---|---|---|---|---|"
        for (i = 1; i <= lines; i++) { split(all[i], f, "\t"); printf "| %s | %s | %s | %s | %s | %s | %s |\n", f[1], f[2], f[15], f[16], f[2] ? f[17] : "", f[18], f[19] }
        while ((getline line < themes) > 0) if (!head++) print "\n| model | the same seed in two themes | two seeds in one theme |\n|---|---|---|"; else { split(line, f, "\t"); printf "| %s | %s | %s |\n", f[1], f[2], f[3] }
        print "\n" (bad ? bad " of them are not right: fewer than 16 made, or the first seed made again is not the same." : "All were made, and the first seed made again is the same to the last point.")
        exit bad > 0
    }' themes="${out}/themes.tsv" "${out}/numbers.tsv" > "${out}/report.md" || code=1
faces=$(grep -c "on each other" "${out}/log" || true)
[[ "${faces}" == 0 ]] || echo "!! ${faces} faces on each other, see [${out}/log]"
sed -n '/^## /,$p' "${out}/report.md"
echo "+ ${out}/report.md"
exit "${code}"
