#!/usr/bin/env bash
# Checks every face of the chunks' meshes as they're really drawn: missing, extra and turned ones, and where
#   bash bsh/tool.sh mesh_faces [--menu] [--move] [--seconds <n,n>] [--seed <n>] [--software] [--dev] [--nobuild] [game args]
#   bash bsh/tool.sh mesh_faces <file>     one exported already
#   - --move: the player's put a chunk away every few seconds, then 100 blocks (the control pipe's move, not on windows), so chunks
#     stream in and change their detail while they're checked, then once they've settled
#   - plays a new world by itself, --menu stays in the menu's halls; checked at 30 and 60 seconds unless told
#   - a release build on this computer's gpu; --software draws on the cpu, --dev a debug build
#   - the game's --export writes them (doc/howto/export.md), bsh/tools/mesh_faces.c checks them; exits 1 if any are wrong
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/shared/game.sh
source bsh/devops/host.sh
tool="bin/mesh_faces${host_exe:-}"
if [[ ! -x "${tool}" || bsh/tools/mesh_faces.c -nt "${tool}" || bsh/tools/export_read.c -nt "${tool}" ]]; then
    mkdir -p bin
    "$(host_cc)" -std=gnu99 -O2 -Wall bsh/tools/mesh_faces.c -o "${tool}" -lm || exit 2
fi
[[ $# -gt 0 && -f "$1" ]] && { "${tool}" "$1"; exit; }
seconds=30,60
seed=1
move=0
kind=--release
build=1
game=(--autostart)
screen=()
# no display: drawn on the gpu with no window (as bsh/tst.sh --gpu)
if ! is_windows_host && [[ -z "${WAYLAND_DISPLAY:-}${DISPLAY:-}${SDL_VIDEODRIVER:-}" ]]; then
    screen=(SDL_VIDEODRIVER=offscreen)
fi
while [[ $# -gt 0 ]]; do
    case "$1" in
        --menu) game=() ;;
        --move) move=1; seconds=26,32,38,44,50,56,64,90 ;;
        --seconds) seconds="$2"; shift ;;
        --seed) seed="$2"; shift ;;
        --dev) kind=--debug ;;
        --nobuild) build=0 ;;
        --software)
            lavapipe=$(ls /usr/share/vulkan/icd.d/lvp_icd*.json 2> /dev/null | head -1)
            screen=(SDL_VIDEODRIVER=offscreen VK_DRIVER_FILES="${lavapipe}" VK_ICD_FILENAMES="${lavapipe}") ;;
        *) break ;;
    esac
    shift
done
if [[ "${build}" == 1 ]]; then
    bash bsh/build.sh "${zox_game_name}" "${kind}" > /dev/null || { echo "!! build failed"; exit 2; }
fi
folder=bin/${zox_game_name}_*sdl
[[ "${kind}" == --debug ]] && folder=bin/${zox_game_name}_*sdl_dev
bin=$(ls -t ${folder}/"${zox_game_name}"*"${host_exe:-.bin}" 2> /dev/null | head -1)
if [[ -z "${bin}" ]] || ! grep -q -- --export "${bin}"; then
    echo "!! no build with --export, run without --nobuild"
    exit 2
fi
out="${PWD}/tst/mesh_faces"
mkdir -p "${out}"
# the game reads these paths from a file, git bash's /c/ means nothing to it
is_windows_host && out="$(cygpath -m "${out}")"
parts=chunks3.ChunkPosition,chunks.NodeDepth,blocks.BlockScale,blocks.BlockMaterial,rendering.RenderDepth,rendering.ChunkMesh,rendering.GpuMesh
parts+=,rendering.MeshBuilt,rendering.BuildMesh,rendering.MeshDirty,rendering.MeshFence,core.Disabled,core.Generating
parts+=,chunks3.VoxelNodeDirty,chunks3.VoxelNodePostDirty,chunks3.ChunkUpdate,chunks3.ChunkLodDirty,voxels:chunks3.ChunkPosition,materials:chunks3.ChunkPosition,mesh:rendering.ChunkMesh
files=()
for at in ${seconds//,/ }; do
    files+=("${out}/${seed}_${at}.bin")
    echo "${at} chunks3.ChunkLinks ${parts} ${out}/${seed}_${at}.bin"
done > "${out}/asks.txt"
rm -f "${files[@]}" "${out}/ctl" "${out}/ctl.out"
if [[ "${move}" == 1 ]]; then
    game+=(--control "${out}/ctl")
    (
        for _ in $(seq 1 200); do
            [[ -p "${out}/ctl" ]] && break
            sleep 0.5
        done
        sleep 20
        for at in "16 1 0" "16 1 0" "0 1 16" "0 1 16" "-32 1 0" "0 1 -48" "100 10 100"; do
            [[ -p "${out}/ctl" ]] || exit
            echo "move ${at}" > "${out}/ctl"
            sleep 6
        done
    ) &
    mover=$!
fi
(cd "$(dirname "${bin}")" && env "${screen[@]}" zox_tst_seed="${seed}" timeout 900 "./$(basename "${bin}")" --export "${out}/asks.txt" "${game[@]}" \
    --background --nosaves --window 1280x720 "$@") > "${out}/game.log" 2>&1 < /dev/null
[[ -n "${mover:-}" ]] && kill "${mover}" 2> /dev/null
rm -f "${out}/ctl"
wrong=0
for file in "${files[@]}"; do
    echo "== $(basename "${file}" .bin | sed 's/_/, second /; s/^/seed /')"
    if [[ ! -f "${file}" ]]; then
        echo "!! not written, see [${out}/game.log]"
        wrong=2
        continue
    fi
    "${tool}" "${file}" || wrong=$?
done
exit "${wrong}"
