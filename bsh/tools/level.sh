#!/usr/bin/env bash
# Boots a game right into one of its levels (src/res/graphs/<level>.graph): one puzzle on its own, in seconds, in a window to play by hand
#   bash bsh/tool.sh level [<game>] <level> [--build] [game args]           in a window, till it's closed
#   bash bsh/tool.sh level [<game>] <level> --plays [--shots n] [--task t]  both characters play it by its file of moves (the game's res/plays): a
#                                                     picture each n seconds (3) and its log in the game's out/<date>/<task>/<level>/, solved or it exits 1
#   the binary is the last one built, or --build; the game's name can be left out in its own repository
set -euo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/host.sh
source bsh/shared/game.sh
game="${zox_game_name}"
link_sample "${1:-}"
[[ -n "${1:-}" && -f "gam/$1/_.c" ]] && game=$1 && shift
[[ -n "${1:-}" ]] || { sed -n '2,6p' "$0"; exit 0; }
level=$1 && shift
plays=0 every=3 task=levels built=(--nobuild) args=()
while [[ $# -gt 0 ]]; do
    case "$1" in
        --plays) plays=1 ;;
        --shots) every=$2 && shift ;;
        --task) task=$2 && shift ;;
        --build) built=() ;;
        *) args+=("$1") ;;
    esac
    shift
done
[[ -f "gam/${game}/res/graphs/${level}.graph" ]] || { echo "! no level [gam/${game}/res/graphs/${level}.graph]"; exit 1; }
export zox_play_dir="${PWD}/tst/level_${level}"
if [[ ${plays} == 0 ]]; then
    bash bsh/tools/play.sh start "${game}" "${built[@]}" --show --level "${level}" "${args[@]}"
    while kill -0 "$(cat "${zox_play_dir}/game.pid")" 2> /dev/null; do sleep 1; done
    exit 0
fi
root=$(git -C "$(realpath "gam/${game}")" rev-parse --show-toplevel)
out="${root}/out/$(date +%F)/${task}/${level}"
mkdir -p "${out}"
rm -f "${out}"/*.png "${out}/play.log"
bash bsh/tools/play.sh start "${game}" "${built[@]}" --level "${level}" --plays --says "$(host_path "${out}/state.txt")" "${args[@]}" > /dev/null
log="${zox_play_dir}/game.log"
ended='\[play\] \[.{2,}\] (solved|not solved|failed)|\[play\] there.s no'
trap 'bash bsh/tools/play.sh stop' EXIT
# till its robots have their first orders
for _ in $(seq 1 120); do grep -qE '\[play\] (goes|there)' "${log}" && break; sleep 0.5; done
grep -qE '\[play\] (goes|there)' "${log}" || { echo "! [${level}] isn't there after a minute"; grep -E 'ERROR|WARNING' "${log}"; exit 1; }
for shot in $(seq -w 1 99); do
    bash bsh/tools/play.sh "${shot}" > /dev/null
    mv "${zox_play_dir}/${shot}.png" "${out}/"
    grep -qE "${ended}" "${log}" && break
    kill -0 "$(cat "${zox_play_dir}/game.pid")" 2> /dev/null || break
    for _ in $(seq 1 $((every * 2))); do grep -qE "${ended}" "${log}" && break; sleep 0.5; done
done
grep -E '\[play\]|ERROR|WARNING' "${log}" > "${out}/play.log" || true
grep '\[play\]' "${out}/play.log" || true
echo "> [${out}]"
grep -qE '\[play\] \[.{2,}\] solved' "${log}"
