#!/usr/bin/env bash
# What view_texture and view_texture_graph share: names or .graph files drawn by the game (--texture-sheet, src/textures/dbg/sheet.c)
#   source bsh/devops/texture_sheet.sh, from a script in bsh/tools:
#   texture_sheet_begin "$@"        <name or file>[,more] [--game <game>] [--seed <n>] [--out <folder>] [--build] [--nobuild]
#   texture_sheet_run [<game args>] its log lines by [view], a file's by [graph]; fails if any says fault
#   - its game is built only when its code is newer than its build: a graph's file isn't in it, so that needs none
source bsh/devops/pictures.sh

texture_sheet_begin() {
    local names= name arg force=0 bin
    local -a list rest=()
    if [[ $# == 0 || "$1" == --* ]]; then
        echo "!! which texture? its name (grass) or its file (my_tile.graph), several with commas between"
        exit 1
    fi
    IFS=, read -ra list <<< "$1"
    for name in "${list[@]}"; do
        if [[ "${name}" == *.graph ]]; then
            [[ -f "${name}" ]] || { echo "!! no file [${name}]"; exit 1; }
            name="$(realpath "${name}")"
        fi
        names+="${name}"$'\n'
    done
    shift
    # the first linked game with textures of files, its default having none
    pictures_game="${zox_game_name}"
    if [[ ! -d "gam/${pictures_game}/res/graphs/textures" ]]; then
        arg=$(ls -d gam/*/res/graphs/textures 2>/dev/null | head -1)
        [[ -z "${arg}" ]] || pictures_game=$(basename "${arg%/res/graphs/textures}")
    fi
    while [[ $# -gt 0 ]]; do
        case "$1" in
            --game) pictures_game="$2"; shift 2 ;;
            --build) force=1; shift ;;
            *) rest+=("$1"); shift ;;
        esac
    done
    pictures_begin out/view_texture ${rest[@]+"${rest[@]}"}
    printf "%s" "${names}" > "${shots}/names"
    bin=$(ls -t bin/"${pictures_game}"_*_dev/"${pictures_game}"-dev"${host_exe:-.bin}" 2>/dev/null | head -1)
    if [[ ${build} == 1 && ${force} == 0 && -n "${bin}" ]] && grep -q -- "--texture-sheet" "${bin}" &&
        [[ -z "$(find -L src "gam/${pictures_game}" -name '*.c' -newer "${bin}" -print -quit)" ]]; then
        build=0
    fi
}

texture_sheet_run() {
    local log
    log=$(pictures_draw "view\]|\[graph" --texture-sheet-out "${shots}" --texture-sheet-seed "${seed}" "$@" --texture-sheet "${shots}/names") || true
    printf '%s\n' "${log}" | sed -E 's/\x1b\[[0-9;]*m//g; s/^\[[0-9:.]+\] (\[ERROR\] )?//'
    rm -f -- "${shots}/names"
    if ! grep -qF "[view] done" <<< "${log}"; then
        echo "!! it stopped before its end"
        return 1
    fi
    ! grep -qE ": fault, |ERROR" <<< "${log}"
}
