#!/usr/bin/env bash
# The samples' pictures (img/samples/<name>.gif, the readmes' grids): each played by itself for some seconds, all one size
#   bash bsh/tool.sh sample_gifs [names..]
#   offscreen on software vulkan (bsh/tools/play.sh), with imagemagick for their colours and size on disk
set -euo pipefail
cd "$(dirname "$0")/../.."
size=384x216
pipe=tst/play/ctl
say() { printf '%s\n' "$@" > "${pipe}"; }
hold() { say "hold $1"; sleep "$2"; say "let $1"; }
# the view turned: so many pixels a frame, for so many frames
mouse=240
turn() { for ((i = 0; i < $2; i++)); do mouse=$((mouse + $1)); echo "mouse ${mouse} 108"; done > "${pipe}"; }

play_platformer() {
    say "hold a"; sleep 1.2; say "key space"; sleep 1.2; say "key space"; sleep 1.2; say "let a" "hold d"
    sleep 0.8; say "key space"; sleep 1.2; say "key space"; sleep 1.5; say "let d"
}
play_topdown() { hold w 1.2; hold a 1.2; hold s 1; hold d 1.8; }
walk_about() { say "hold w"; sleep 1.5; turn 6 60; sleep 1; say "key space"; sleep 1; turn -4 60; sleep 1.5; say "let w"; }
play_thirdperson() { for _ in 1 2 3 4 5 6; do say "wheel 1"; done; walk_about; }
play_humanoid() { sleep 8; }
play_firstperson() { walk_about; }
play_firstperson_smooth() { walk_about; }
play_graybox() { say "hold w"; sleep 1.5; turn -2 40; sleep 1.2; say "key space"; sleep 1; turn 3 50; sleep 1; say "let w"; }
play_lift() { sleep 8; }
play_door() { sleep 1; hold w 5.5; sleep 3; }
play_stones() { sleep 1; say "hold w"; for _ in 1 2 3 4 5 6; do sleep 1; say "key space"; done; say "let w"; sleep 1; }
play_cube() { sleep 5; }
play_fall() { sleep 6; }
play_parents() { sleep 8; }
play_camera() { sleep 8; }
play_light() { sleep 8; }
play_many() { sleep 6; }
play_lines() { sleep 6; }
play_particles() { sleep 6; }
play_push() { sleep 8; }
# the pointer put in a corner before the picture starts, for those that show nothing it points at
pointer_away() { say "mouse 383 215"; sleep 1; }
prep_texture() { pointer_away; }
prep_file() { pointer_away; }
prep_model() { pointer_away; }
prep_crates() { pointer_away; }
prep_stool() { pointer_away; }
prep_pins() { pointer_away; }
play_texture() { sleep 4; }
play_file() { sleep 4; }
play_model() { sleep 8; }
play_crates() { sleep 8; }
play_stool() { sleep 8; }
play_pins() { sleep 8; }
play_button() { for _ in 1 2 3 4 5; do say "click 192 146"; sleep 0.8; done; }
play_voxels() { say "down right"; sleep 0.3; say "hold w"; sleep 1.5; turn 3 60; sleep 2; say "let w" "up right"; }
play_menu() { sleep 1; say "mouse 194 73"; sleep 1; say "click 194 73"; sleep 2; say "mouse 194 147"; sleep 1; say "click 194 147"; sleep 9; }

names=("$@")
(( $# )) || names=($(declare -F | sed -n 's/^declare -f play_//p'))
export SDL_AUDIODRIVER=dummy
mkdir -p img/samples
for name in "${names[@]}"; do
    declare -F "play_${name}" > /dev/null || { echo "!! no moves for [${name}] in $0" >&2; exit 1; }
    raw="${PWD}/tst/play/${name}.gif"
    bash bsh/tools/play.sh start "${name}" --window "${size}"
    # its land is there: the one of voxels walked on streams it in, slow on software vulkan
    [[ ${name} == firstperson ]] && sleep 45 || sleep 14
    mouse=192
    say "mouse ${mouse} 108" "key lshift"
    sleep 3     # the sign of a keyboard in use is gone
    ! declare -F "prep_${name}" > /dev/null || "prep_${name}"
    say "gif ${raw} 10"
    "play_${name}"
    say "gif end"
    until grep -q "^gif of" tst/play/ctl.out; do sleep 0.2; done
    bash bsh/tools/play.sh stop
    magick "${raw}" -coalesce -dither None -colors 256 -layers optimize "img/samples/${name}.gif"
    echo "+ [img/samples/${name}.gif] $(du -h "img/samples/${name}.gif" | cut -f1)"
done
