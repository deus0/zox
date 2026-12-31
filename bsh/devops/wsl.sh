#!/usr/bin/env bash
# A script of bsh/ run by this machine's wsl, on windows: what only runs on linux (bsh/reload.sh --wsl, bsh/tst.sh <name> --wsl)
#   bash bsh/devops/wsl.sh bsh/reload.sh --game zeland
#   - in a copy of this worktree on wsl's own disk (~/.cache/zox/<folder>): windows' is slow from there. What changed here is
#     copied first, what's built there stays there
#   - what's here is listed here, by time and size, a second: listed from wsl it's 15
#   - zox_wsl=<name>: that one of them, not wsl's usual
set -euo pipefail
cd "$(dirname "$0")/../.."
command -v wsl.exe > /dev/null || { echo "!! no wsl here: wsl --install, then restart" >&2; exit 2; }
folder=$(cygpath -m "$(pwd -P)" | sed -E 's/^(.):/\/mnt\/\L\1/')
mkdir -p tst
# headers the build writes aren't copied: there it writes its own, or every object would be older than them. A game or a sample
#  is a link in gam/, followed
find -L bsh src res raw sam inc ext gam makefile -path ext/sdl3 -prune -o -name .git -prune -o \
    -type f ! -name _.h ! -name modules.h -printf '%T@ %s %p\n' | LC_ALL=C sort > tst/wsl.$$
trap 'rm -f "tst/wsl.$$"' EXIT
MSYS_NO_PATHCONV=1 wsl.exe ${zox_wsl:+-d "${zox_wsl}"} -- bash "${folder}/bsh/devops/wsl_copy.sh" "${folder}" "tst/wsl.$$" "$@"
