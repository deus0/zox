#!/usr/bin/env bash
# A tool's pictures by the game: builds it, runs it with the tool's launch argument and no display, its bmps to pngs
#   source bsh/devops/pictures.sh, from a script in bsh/tools:
#   pictures_begin <folder> "$@"        its options: [<seed>] [--seed <n>] [--out <folder>] [--nobuild]
#   pictures_run <tag> <game args>      the game's log lines by [tag] and its errors; its bmps are written to ${shots}
#   pictures_draw <tag> <game args>     only that, for a tool making its own of them
#   - <folder>/<seed>_<picture>.png, seed 1; the seed is its world's too. Left as bmps without imagemagick
#   - on windows its window's hidden (--background), there's no driver without a display
#   - pictures_game=<game> before them: not the default (bsh/shared/game.sh)
#   - its first game argument must be in the build, an older one is refused
source bsh/devops/host.sh
source bsh/shared/game.sh

pictures_begin() {
    seed=1
    build=1
    out="$(realpath -m "$1")"
    shift
    [[ $# -gt 0 && "$1" != --* ]] && seed="$1" && shift
    while [[ $# -gt 0 ]]; do
        case "$1" in
            --seed) seed="$2"; shift 2 ;;
            --out) out="$(realpath -m "$2")"; shift 2 ;;
            --nobuild) build=0; shift ;;
            *) echo "!! unknown [$1]"; exit 1 ;;
        esac
    done
    shots=$(mktemp -d)
}

# builds and runs it, its pictures left in ${shots}
pictures_draw() {
    local tag="$1" game="${pictures_game:-${zox_game_name}}" bin lavapipe
    local -a screen=()
    shift
    if [[ ${build} == "1" ]]; then
        bash bsh/build.sh "${game}" --debug --logs > /dev/null || { echo "!! build failed"; exit 1; }
    fi
    bin=$(ls -t bin/"${game}"_*_dev/"${game}"-dev"${host_exe:-.bin}" 2>/dev/null | head -1)
    if [[ -z "${bin}" ]] || ! grep -q -- "$1" "${bin}"; then
        echo "!! no dev build with [$1], run without --nobuild"
        exit 1
    fi
    mkdir -p "${out}"
    if ! is_windows_host; then
        lavapipe=$(ls /usr/share/vulkan/icd.d/lvp_icd*.json 2>/dev/null | head -1)     # software drawing, no display needed
        screen=(SDL_VIDEODRIVER=offscreen VK_DRIVER_FILES="${lavapipe}" VK_ICD_FILENAMES="${lavapipe}")
    fi
    (cd "$(dirname "${bin}")" && env "${screen[@]}" zox_tst_seed="${seed}" nice -n 10 timeout 300 stdbuf -oL "./$(basename "${bin}")" \
        --background --nosaves --window 1280x720 "$@" 2>&1 | grep -E "\[${tag}\]|ERROR")
}

pictures_run() {
    local f name
    pictures_draw "$@"
    for f in "${shots}"/*.bmp; do
        [[ -s "${f}" ]] || continue
        name="${out}/${seed}_$(basename "${f}" .bmp)"
        if command -v magick > /dev/null; then
            magick "${f}" "${name}.png" && rm "${f}"
        else
            mv "${f}" "${name}.bmp"
        fi
    done
    rmdir "${shots}"
    ls "${out}/${seed}"_*
}
