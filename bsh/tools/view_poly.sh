#!/usr/bin/env bash
# A model of a build's graph (res/graphs/poly) as a picture, or turning: the turntable sample drawn by the game's own renderer
#   bash bsh/tool.sh view_poly <model>.. [--turn] [--graph] [--out <folder>] [--size <w>x<h>] [--down <degrees>] [--from <degrees>] [--theme <seed>]
#   - <out>/<model>.png each (out/view_poly). A model is its name, or its name and values: "fountain spouts=12"
#   - --turn: <out>/<model>.gif too, all the way round
#   - --down 23: how far down on it the view looks; -25: up at it, a ceiling's light. --from 215: where round it the view is, 35 for what looks north
#   - --theme 3: in the colours and materials of a realm of that seed, <out>/<model>_theme3.png
#   - --graph: <out>/<model>_graph.png too, its nodes and wires as the editor has them
#   - faces that lie on each other, which flicker, are said with where they are. Files are read as they are on disk: a value changed needs no build
set -euo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/host.sh
models=() turn=0 graph=0 out=out/view_poly size=960x720 down=23 from=215 theme=()
while [[ $# -gt 0 ]]; do
    case "$1" in
        --turn) turn=1; shift ;;
        --graph) graph=1; shift ;;
        --out) out="$2"; shift 2 ;;
        --down) down="$2"; shift 2 ;;
        --from) from="$2"; shift 2 ;;
        --theme) theme=(--theme "$2"); shift 2 ;;
        --size) size="$2"; shift 2 ;;
        --*) echo "!! unknown [$1]"; exit 1 ;;
        *) models+=("$1"); shift ;;
    esac
done
((${#models[@]})) || { sed -n '2,9s/^# \{0,1\}//p' "$0"; exit 1; }
mkdir -p "${out}"
log=tst/play/game.log build=()
for model in "${models[@]}"; do
    file="res/graphs/poly/${model%% *}.graph"
    to="${model// /_}${theme[1]:+_theme${theme[1]}}"
    bash bsh/tools/play.sh start turntable "${build[@]}" --window "${size}" --model "${model}" --down "${down}" --from "${from}" ${theme[@]+"${theme[@]}"} > "${out}/play.log" 2>&1 || { tail -20 "${out}/play.log"; exit 1; }
    build=(--nobuild)
    for ((i = 0; i < 120; i++)); do
        grep -q "\[turntable\] .* is there" "${log}" && break
        sleep 0.25
    done
    if ((i >= 120)); then
        echo "!! [${model}] wasn't built, see [${log}]"
    else
        bash bsh/tools/play.sh "poly_${to}" "mouse 1 1" "key lshift" "wait 200" > /dev/null
        cp "tst/play/poly_${to}.png" "${out}/${to}.png"
        echo "+ ${out}/${to}.png"
        if ((turn)); then
            echo "gif $(host_path "${PWD}/tst/play/poly.gif") 12" >> tst/play/ctl
            sleep 30        # turntable_turn_system's 12 degrees a second
            echo "gif end" >> tst/play/ctl
            for ((i = 0; i < 300; i++)); do
                grep -q "^gif of" tst/play/ctl.out && break
                sleep 0.2
            done
            cp tst/play/poly.gif "${out}/${to}.gif" && echo "+ ${out}/${to}.gif" || echo "!! no gif made, see [tst/play/ctl.out]"
        fi
    fi
    bash bsh/tools/play.sh stop
    sleep 1             # its pipe is let go of, its log written
    grep -E "ERROR.*(graph|build)|on each other" "${log}" || true
    if ((graph)); then
        bash bsh/tools/nodegraph.sh --input "${file}" --preview --layout-only --output "${out}/graphs" > "${out}/graph.log" 2>&1 && cp "${out}/graphs/nodegraph.png" "${out}/${to}_graph.png" \
            && echo "+ ${out}/${to}_graph.png" || tail -3 "${out}/graph.log"
    fi
done
