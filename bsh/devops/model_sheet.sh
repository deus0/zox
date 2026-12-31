#!/usr/bin/env bash
# What view_block, view_block_graph, view_item and view_item_graph share: names or .graph files drawn by the game (--model-sheet,
#   src/debug/dbg/model_sheet.c)
#   source bsh/devops/model_sheet.sh, from a script in bsh/tools:
#   model_sheet_begin <folder> <what> "$@"     <name or file>[,more] [--seed <n>] [--out <folder>] [--build] [--nobuild] [--write <file or folder>]
#   model_sheet_run [<game args>]              its log lines by [view], a file's by [graph]; fails if any says fault
#   - its game is built only when its code is newer than its build: a graph's file isn't in it, so that needs none
#   - the game is the one with res/graphs, or zox_game_name's
source bsh/devops/pictures.sh

model_sheet_begin() {
    local folder="$1" what="$2" name file
    shift 2
    if [[ $# == 0 || "$1" == --* ]]; then
        echo "!! which ${what}? its name (\"clay pot\") or its file (my_pot.graph), several with commas between"
        exit 1
    fi
    names=
    IFS=, read -ra list <<< "$1"
    for name in "${list[@]}"; do
        if [[ "${name}" == *.graph ]]; then
            [[ -f "${name}" ]] || { echo "!! no file [${name}]"; exit 1; }
            name="$(realpath "${name}")"
        fi
        names+="${name}"$'\n'
    done
    shift
    force=0
    rest=()
    write=
    while [[ $# -gt 0 ]]; do
        case "$1" in
            --build) force=1; shift ;;
            --write) write="$(realpath -m "${2:?a file or a folder}")"; shift 2 ;;
            *) rest+=("$1"); shift ;;
        esac
    done
    pictures_begin "${folder}" ${rest[@]+"${rest[@]}"}
    printf "%s" "${names}" > "${shots}/names"
    # the default game has no graph files: the first linked one that does
    if [[ ! -d "gam/${zox_game_name}/res/graphs" ]]; then
        file=$(ls -d gam/*/res/graphs 2>/dev/null | head -1)
        [[ -z "${file}" ]] || pictures_game=$(basename "${file%/res/graphs}")
    fi
    local game="${pictures_game:-${zox_game_name}}" bin
    bin=$(ls -t bin/"${game}"_*_dev/"${game}"-dev"${host_exe:-.bin}" 2>/dev/null | head -1)
    if [[ ${build} == 1 && ${force} == 0 && -n "${bin}" ]] && grep -q -- "--model-sheet" "${bin}" &&
        [[ -z "$(find -L src "gam/${game}" -name '*.c' -newer "${bin}" -print -quit)" ]]; then
        build=0
    fi
}

model_sheet_run() {
    local log status=0
    log=$(pictures_draw "view\]|\[graph" --model-sheet "${shots}/names" --model-sheet-seed "${seed}" "$@") || true
    printf '%s\n' "${log}" | sed -E 's/\x1b\[[0-9;]*m//g; s/^\[[0-9:.]+\] (\[ERROR\] )?//'
    rm -f -- "${shots}/names"
    if ! grep -qF "[view] done" <<< "${log}"; then
        echo "!! it stopped before its end"
        return 1
    fi
    ! grep -qF ": fault, " <<< "${log}"
}

# each of its pictures as a png in the folder
model_sheet_pictures() {
    local shot name
    for shot in "${shots}"/*.bmp; do
        [[ -s "${shot}" ]] || continue
        name="${out}/$(basename "${shot}" .bmp).png"
        magick "${shot}" "${name}" && rm -f -- "${shot}"
        echo "> ${name}"
    done
    rmdir "${shots}"
}

# each one's sheet
model_sheet_sheets() {
    local status=0
    model_sheet_run --model-sheet-out "${shots}" --window 1500x900 "$@" || status=1
    model_sheet_pictures
    return "${status}"
}

# each one's graph as the editor draws it, each step's picture beside its node (bsh/tools/nodegraph.sh)
model_sheet_graphs() {
    local status=0 graph name fresh=() folder
    model_sheet_run --model-sheet-graphs --model-sheet-out "${shots}" "$@" || status=1
    local binary=bin/nodegraph_models_v2/nodegraph_models_v2.bin editor=tst/bin/tst_nodegraph_preview_opengl/tst_nodegraph_preview_opengl.bin
    if [[ -x "${binary}" && -x "${editor}" && -n "$(find src/nodes src/models src/editor -name '*.c' -newer "${editor}" -print -quit)" ]]; then
        fresh=(--build)
    fi
    for graph in "${shots}"/*.graph; do
        [[ -s "${graph}" ]] || continue
        name="$(basename "${graph}" .graph)"
        folder="${shots}/run"
        if bash bsh/tools/nodegraph.sh --input "${graph}" --output "${folder}" --preview --seed "${seed}" ${fresh[@]+"${fresh[@]}"} > "${shots}/log"; then
            mv "${folder}/nodegraph.png" "${out}/${name}_graph.png"
            echo "> ${out}/${name}_graph.png"
        else
            cat "${shots}/log"
            status=1
        fi
        fresh=()
        rm -f -- "${graph}" "${shots}/log"
        find "${folder}" -type f -delete
        find "${folder}" -depth -type d -empty -delete
    done
    rmdir "${shots}"
    return "${status}"
}

# each one's graph in the short form: to a file, or one each into a folder
model_sheet_lines() {
    local to="$1" status=0 graph
    model_sheet_run --model-sheet-write --model-sheet-out "${shots}" "${@:2}" | sed '/: written to \[/d' || status=1
    for graph in "${shots}"/*.graph; do
        [[ -s "${graph}" ]] || continue
        [[ "${to}" == *.graph ]] && name="${to}" || name="${to}/$(basename "${graph}")"
        mkdir -p "$(dirname "${name}")"
        mv -- "${graph}" "${name}"
        echo "> ${name}"
    done
    rmdir "${shots}"
    return "${status}"
}

# each one's sheet, or with --write its graph
model_sheet_show() {
    if [[ -n "${write}" ]]; then
        model_sheet_lines "${write}" "$@"
    else
        model_sheet_sheets "$@"
    fi
}
