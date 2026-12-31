#!/usr/bin/env bash
# bsh/devops/wsl.sh's half, in wsl: what changed in a worktree of windows' copied here, and a script run in it
#   bash wsl_copy.sh <worktree> <its files, listed> <script> [options]
#   - a file copied is as new as now: windows' clock and this one aren't the same, and an object has to be older than what changed
set -euo pipefail
from=$1
list=$1/$2
shift 2
for tool in gcc make flock objcopy; do
    command -v "${tool}" > /dev/null || { echo "!! wsl has no [${tool}]: sudo apt install build-essential" >&2; exit 2; }
done
to=${HOME}/.cache/zox/$(tr -c 'a-zA-Z0-9\n' _ <<< "${from#/mnt/}")
mkdir -p "${to}"
cd "${to}"
exec {copying}> copying
flock "${copying}"
touch copied
cp "${list}" copied.now
export LC_ALL=C
paths() { cut -d ' ' -f 3- "$1" | sort; }
comm -13 copied copied.now | cut -d ' ' -f 3- > changed
comm -23 <(paths copied) <(paths copied.now) | tr '\n' '\0' | xargs -0 -r rm -f --
if [[ -s changed ]]; then
    echo "> copying [$(wc -l < changed)] files to wsl"
    tar -C "${from}" -chf - -T changed | tar -xmf -
fi
mv copied.now copied
exec {copying}>&-
unset LC_ALL
exec bash "$@"
