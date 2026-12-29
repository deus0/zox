#!/usr/bin/env bash
# Plays a running game through its control pipe (--control, src/debug/ins/control.c): scripted from a shell, no window needed
#   bash bsh/tool.sh play start [<game>] [--nobuild] [game args] built, then offscreen (software vulkan), its pipe in tst/play/
#   bash bsh/tool.sh play <shot> [lines..]            sends the lines, then a screenshot tst/play/<shot>.png, waits for it
#   bash bsh/tool.sh play stop
#   lines: mouse x y | click x y [right] | down|up [right] | wheel n | key <name> | hold|let <name> | type <text> |
#          wait <frames> | gif <file> [fps] | gif end |
#          pad <button> [frames] | stick left|right x y | aim left|right yaw pitch|off | hand left|right x y z | head yaw pitch [roll]|off | hands (XR) |
#          target | /<terminal command>; x y are the screenshot's pixels; replies in tst/play/ctl.out
set -euo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/host.sh
source bsh/shared/game.sh
dir="${PWD}/tst/play"
mkdir -p "${dir}"
case "${1:-}" in
    start)
        shift
        game="${zox_game_name}"
        link_sample "${1:-}"
        [[ -n "${1:-}" && -f "gam/$1/_.c" ]] && game=$1 && shift
        build=1
        [[ "${1:-}" == --nobuild ]] && build=0 && shift
        [[ -f "${dir}/game.pid" ]] && kill "$(cat "${dir}/game.pid")" 2> /dev/null || true
        rm -f "${dir}/ctl" "${dir}/ctl.out"
        bin="bin/${game}-dev.bin"
        [[ ${build} == 0 && -x "${bin}" ]] || bash bsh/build.sh "${game}" --debug --logs > "${dir}/build.log" 2>&1 || { tail "${dir}/build.log"; exit 1; }
        lavapipe=$(ls /usr/share/vulkan/icd.d/lvp_icd*.json 2> /dev/null | head -1)
        SDL_VIDEODRIVER=offscreen VK_DRIVER_FILES="${lavapipe}" VK_ICD_FILENAMES="${lavapipe}" setsid stdbuf -oL \
            "./${bin}" --background --tiny --nosaves --control "${dir}/ctl" "$@" > "${dir}/game.log" 2>&1 < /dev/null &
        echo $! > "${dir}/game.pid"
        for _ in $(seq 1 120); do [[ -f "${dir}/ctl.out" ]] && break; sleep 0.5; done
        echo "> playing [${game}], pipe [${dir}/ctl], log [${dir}/game.log]"
        ;;
    stop)
        kill "$(cat "${dir}/game.pid")" 2> /dev/null || true
        rm -f "${dir}/game.pid"
        ;;
    "")
        sed -n '2,8p' "$0"
        ;;
    *)
        shot="$1"
        shift
        for line in "$@"; do echo "${line}" > "${dir}/ctl"; done
        echo "shot ${dir}/${shot}.bmp" > "${dir}/ctl"
        for _ in $(seq 1 600); do grep -q "^shot ${dir}/${shot}.bmp" "${dir}/ctl.out" && break; sleep 0.5; done
        magick "${dir}/${shot}.bmp" "${dir}/${shot}.png" && rm "${dir}/${shot}.bmp"
        grep -v "^>" "${dir}/ctl.out" | tail -n 5
        echo "> [${dir}/${shot}.png]"
        ;;
esac
