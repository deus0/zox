#!/usr/bin/env bash
# A clip of a game played by a script: the same world, moves and clock every run, so two of them show what a change did
#   bash bsh/tool.sh play_clip <moves file> [--game <game>] [--seed <n>] [--size WxH] [--out <folder>] [--nobuild]
#   - its moves are the control pipe's lines (src/debug/ins/control.c), a frame a line and 60 frames a second: hold d, wait 90, let d
#   - <folder>/<moves>.mp4 (out/clips), and a strip of it to read, <moves>_strip.png: a picture every 6 frames, left to right
set -euo pipefail
cd "$(dirname "$0")/../.."
source bsh/shared/game.sh
moves="${1:?which moves? a file of them}"
[[ -s "${moves}" ]] || { echo "!! no file [${moves}]"; exit 1; }
shift
game="${zox_game_name}" seed=666 size=640x360 out=out/clips build=()
while (( $# )); do
    case "$1" in
        --game) game="$2"; shift 2 ;;
        --seed) seed="$2"; shift 2 ;;
        --size) size="$2"; shift 2 ;;
        --out) out="$2"; shift 2 ;;
        --nobuild) build=(--nobuild); shift ;;
        *) echo "!! unknown [$1]"; exit 1 ;;
    esac
done
name="$(basename "${moves%.*}")"
source bsh/devops/host.sh
gif="${PWD}/tst/play/${name}.gif"
mkdir -p "${out}"
export SDL_AUDIODRIVER=dummy zox_tst_seed="${seed}"
bash bsh/tools/play.sh start "${game}" ${build[@]+"${build[@]}"} --window "${size}" --autostart
trap 'bash bsh/tools/play.sh stop' EXIT
# its own clock from the start, then long enough for a world to be made and stood in
{ echo "time 0.0166667"; echo "wait 900"; echo "gif $(host_path "${gif}") 60"; grep -v '^#' "${moves}"; echo "gif end"; } >> tst/play/ctl
for _ in $(seq 1 600); do grep -q "^gif of" tst/play/ctl.out && break; sleep 0.5; done
grep "^gif of" tst/play/ctl.out || { echo "!! no clip made, see [tst/play/game.log]"; exit 1; }
if ! command -v ffmpeg > /dev/null; then
    mv "${gif}" "${out}/${name}.gif"
    python bsh/tools/gif_frames.py "${out}/${name}.gif" "${out}/${name}_strip.png" 12 every 6
    echo "+ [${out}/${name}.gif] [${out}/${name}_strip.png] (no ffmpeg for an mp4)"
    exit 0
fi
ffmpeg -v error -y -min_delay 1 -i "${gif}" -r 60 -vf "pad=ceil(iw/2)*2:ceil(ih/2)*2" -crf 14 -pix_fmt yuv420p -movflags +faststart "${out}/${name}.mp4" < /dev/null
# round the middle, where a player is
ffmpeg -v error -y -i "${out}/${name}.mp4" -vf "select=not(mod(n\,6)),crop=ih*0.5:ih*0.5,tile=16x$(( ($(ffprobe -v error -count_frames -select_streams v -show_entries stream=nb_read_frames -of csv=p=0 "${out}/${name}.mp4") / 6 + 15) / 16 ))" -frames:v 1 "${out}/${name}_strip.png" < /dev/null
rm -f -- "${gif}"
echo "+ [${out}/${name}.mp4] [${out}/${name}_strip.png]"
