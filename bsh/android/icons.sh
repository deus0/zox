#!/usr/bin/env bash
set -euo pipefail
# remakes a game's program icons from its window icon (64x64), its black background clear: gam/<game>/res/textures/game.bmp,
#  or the shared res/textures/game.bmp (the engine's logo, zoxel's too)
#   bash bsh/android/icons.sh [game]
#   - gam/<game>/android/res/mipmap-*/ic_launcher.png: android's launcher (android/build.sh copies them), the logo's in
#     bsh/android/res, for every game and sample with none of its own
#   - gam/<game>/icon.ico: the windows program's (build.sh links it in)
# needs imagemagick (magick), only when the icon changes, what it makes is committed
source "$(dirname "${BASH_SOURCE[0]}")/../shared/game.sh"
game_name="${1:-${zox_game_name}}"
from="gam/${game_name}/res/textures/game.bmp"
out="gam/${game_name}/android/res"
[[ -f ${from} ]] || { from="res/textures/game.bmp"; out="bsh/android/res"; }
# the 4 corners flood filled clear, then scaled up as pixels
clear=(magick "${from}" -alpha set -fill none \
    -draw 'color 0,0 floodfill' -draw 'color 63,0 floodfill' -draw 'color 0,63 floodfill' -draw 'color 63,63 floodfill')
for size in mdpi:48 hdpi:72 xhdpi:96 xxhdpi:144 xxxhdpi:192; do
    mkdir -p "${out}/mipmap-${size%%:*}"
    "${clear[@]}" -filter point -resize "${size##*:}x${size##*:}" -strip "PNG32:${out}/mipmap-${size%%:*}/ic_launcher.png"
done
"${clear[@]}" -filter point -resize 128x128 -strip -define icon:auto-resize=128,64,48,32,16 "gam/${game_name}/icon.ico"
echo "+ Icons [${out}/mipmap-*/ic_launcher.png] [gam/${game_name}/icon.ico]"
