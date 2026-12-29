#!/usr/bin/env bash
# a windows package of a game: bash bsh/devops/windows.sh [game] [build.sh's flags]
set -euo pipefail

bash bsh/build.sh "$@" --windows --x64 --package    # the game first, build.sh takes its name from there alone
