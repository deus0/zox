#!/usr/bin/env bash
# A tool's pictures by the game: builds it, runs it with the tool's launch argument and no display, its bmps to pngs
#   source bsh/devops/pictures.sh, from a script in bsh/tools:
#   pictures_begin <folder> "$@"        its options: [<seed>] [--seed <n>] [--out <folder>] [--nobuild]
#   pictures_run <tag> <game args>      the game's log lines by [tag] and its errors; its bmps are written to ${shots}
#   pictures_draw <tag> <game args>     only that, for a tool making its own of them
#   pictures_clips_check                which clips to make: gif=1, mp4=1, both if neither, no mp4 without ffmpeg; ${size} even
#   pictures_clips <name>               its frame_<n>.bmp to <name>.gif (every other, half the size) and .mp4
#   - pictures_gpu=1 before them: drawn on the gpu, not by software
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
    mkdir -p tst
    shots=$(mktemp -d "${PWD}/tst/shots.XXXXXX")     # on disk, /tmp is often memory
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
        screen=(SDL_VIDEODRIVER=offscreen)
        [[ "${pictures_gpu:-0}" == "1" ]] || screen+=(VK_DRIVER_FILES="${lavapipe}" VK_ICD_FILENAMES="${lavapipe}")
    fi
    (cd "$(dirname "${bin}")" && env "${screen[@]}" zox_tst_seed="${seed}" nice -n 10 timeout "${pictures_seconds:-300}" stdbuf -oL "./$(basename "${bin}")" \
        --background --nosaves --window 1280x720 "$@" 2>&1 | grep --line-buffered -E "\[${tag}\]|ERROR")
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

pictures_clips_check() {
    [[ "${size}" =~ ^[0-9]*[02468]x[0-9]*[02468]$ ]] || { echo "!! --size takes WxH, both even"; exit 1; }
    [[ ${gif} == 0 && ${mp4} == 0 ]] && gif=1 && mp4=1
    if [[ ${mp4} == 1 ]] && ! command -v ffmpeg > /dev/null; then
        echo "> no ffmpeg, so no mp4"
        mp4=0
    fi
}

pictures_clips() {
    local name="$1"
    if [[ ${gif} == 1 ]]; then
        magick -delay 7 -loop 0 "${shots}"/frame_*[02468].bmp -resize 50% -layers optimize "${name}.gif"
    fi
    if [[ ${mp4} == 1 ]]; then
        ffmpeg -v error -y -framerate 30 -i "${shots}/frame_%04d.bmp" -c:v libx264 -crf 16 -preset slow -pix_fmt yuv420p \
            -movflags +faststart "${name}.mp4" < /dev/null
    fi
}
