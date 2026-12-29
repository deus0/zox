#!/usr/bin/env bash
# What a character's body does on real ground, filmed from four sides (the game's --view-motion, src/npcs/dbg/view_motion.c)
#   bash bsh/tool.sh view_motion <motion>[,more] [--kind <kind>] [--gif] [--mp4] [--fps <30|60>] [--slow <n>]
#     [--size <WxH>] [--panel <front|side|back|above|round>] [--game <name>] [--seed <n>] [--out <folder>] [--nobuild]
#   - motions: death, shove (a light one, a hard one), walk, run, stop, stairs, slope, punch, reach, stand,
#     punch_wall, reach_wall, death_stairs, death_edge, jump, crouch, drop (off a ledge); or all
#   - <folder>/<motion>_<kind>.gif and .mp4 (it needs ffmpeg), both unless one's asked for; _strip.png: eight moments from
#     its left; .txt: how far a planted foot slid, a hand from what it reached for, how deep a bone went into its ground, how
#     long till it's still (out/view_motion, seed 1)
#   - --view-motion-crowd <n> (the program's own argument, a release build with --logs): that many of them, nothing filmed, what
#     their bodies cost a frame
#   - --kind: a villager unless said, as view_character's; --game: the one whose realm it's from (zoxel), bsh/shared/game.sh's unless said
#   - --fps: the game's own steps a second (30), a frame each, however slow the computer; --slow 4: played four times slower
#   - --size: the mp4's, 1280x720 unless said, the gif's half that; --panel: that side alone, round closer and turning round it
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/pictures.sh
all=death,shove,walk,run,stop,stairs,slope,punch,reach,stand,punch_wall,reach_wall,death_stairs,death_edge,jump,crouch,drop
[[ $# -gt 0 && "$1" != --* ]] || { echo "!! which motions? ${all}"; exit 1; }
command -v magick > /dev/null || { echo "!! needs imagemagick"; exit 1; }
motions="$1"
[[ "${motions}" == "all" ]] && motions="${all}"
shift
for motion in ${motions//,/ }; do
    [[ ",${all}," == *",${motion},"* ]] || { echo "!! no motion [${motion}], there's ${all}"; exit 1; }
done
kind=villager
fps=30
slow=1
size=1280x720
gif=0
mp4=0
panel=
rest=()
while [[ $# -gt 0 ]]; do
    case "$1" in
        --kind) kind="${2:-}"; shift 2 || exit 1 ;;
        --gif) gif=1; shift ;;
        --mp4) mp4=1; shift ;;
        --fps) fps="${2:-}"; shift 2 || exit 1 ;;
        --slow) slow="${2:-}"; shift 2 || exit 1 ;;
        --size) size="${2:-}"; shift 2 || exit 1 ;;
        --game) pictures_game="${2:-}"; shift 2 || exit 1 ;;
        --panel) panel="${2:-}"; shift 2 || exit 1 ;;
        *) rest+=("$1"); shift ;;
    esac
done
[[ "${fps}" =~ ^[1-9][0-9]*$ && "${slow}" =~ ^[1-9][0-9]*$ ]] || { echo "!! --fps and --slow take a number"; exit 1; }
[[ "${size}" =~ ^[0-9]*[02468]x[0-9]*[02468]$ ]] || { echo "!! --size takes WxH, both even"; exit 1; }
[[ -z "${panel}" || "${panel}" =~ ^(front|side|back|above|round)$ ]] || { echo "!! --panel takes front, side, back, above or round"; exit 1; }
[[ ${gif} == 0 && ${mp4} == 0 ]] && gif=1 && mp4=1
if [[ ${mp4} == 1 ]] && ! command -v ffmpeg > /dev/null; then
    echo "> no ffmpeg, so no mp4"
    mp4=0
fi
pictures_begin out/view_motion "${rest[@]}"

# its frames to a clip: a gif goes no faster than 50 a second, so it has every so many
clips() {
    local name="$1" every=$(((fps / slow + 29) / 30)) picked=() i=0 f
    every=$((every > 0 ? every : 1))
    if [[ ${mp4} == 1 ]]; then
        ffmpeg -v error -y -framerate "${fps}/${slow}" -i "${shots}/frame_%04d.bmp" -c:v libx264 -crf 16 -preset slow -pix_fmt yuv420p \
            -movflags +faststart "${name}.mp4" < /dev/null
    fi
    if [[ ${gif} == 1 ]]; then
        for f in "${shots}"/frame_*.bmp; do
            ((i++ % every == 0)) && picked+=("${f}")
        done
        magick -delay "$((100 * every * slow / fps))" -loop 0 "${picked[@]}" -resize 50% -layers optimize "${name}.gif"
    fi
}

# eight moments of it, its side alone
strip() {
    local name="$1" frames=("${shots}"/frame_*.bmp) picked=() i crop=()
    local w="${size%x*}" h="${size#*x}"
    [[ -n "${panel}" ]] || crop=(-crop "50%x50%+$((w / 2))+0" +repage)
    for ((i = 0; i < 8; i++)); do
        picked+=("${frames[$((i * (${#frames[@]} - 1) / 7))]}")
    done
    magick montage "${picked[@]}" "${crop[@]}" -tile 4x2 -geometry "$((w / 2))x$((h / 2))+2+2" "${name}_strip.png"
}

for motion in ${motions//,/ }; do
    name="${out}/${motion}_${kind//,/_}"
    pictures_draw view_motion --view-motion "${motion}" --view-motion-kind "${kind}" --view-motion-out "${shots}" \
        --view-motion-seed "${seed}" --view-motion-fps "${fps}" ${panel:+--view-motion-panel "${panel}"} \
        --window "${size}" --nopost --nofades --nohud --noskybox | tee "${shots}/numbers.txt"
    build=0
    if [[ ! -s "${shots}/frame_0007.bmp" ]]; then
        echo "!! no pictures of [${motion}], what there is: ${shots}"
        exit 1
    fi
    sed 's/^.*\[view_motion\] //' "${shots}/numbers.txt" > "${name}.txt"
    clips "${name}"
    strip "${name}"
    rm "${shots:?}"/*.bmp "${shots:?}/numbers.txt"
    ls "${name}"[._]*
done
rmdir "${shots}"
