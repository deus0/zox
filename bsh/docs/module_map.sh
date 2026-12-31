#!/usr/bin/env bash
# A picture of which module uses which (bsh/devops/module_deps.sh), low ones at the bottom. Needs graphviz
#   bash bsh/docs/module_map.sh [module] [--all] [--open]     into out/modules/map.png (all.png, <module>.png)
#   - the map: a link other links make already isn't drawn (actions uses maths through bones), nor a module over a third of them use,
#     it's named under the title. --all draws every link and module
#   - red: a link against the import order (src/modules.h), a module using one that comes after it: the ones to untangle
#   - a module: all it uses below it and all that use it above
#   - a module is bigger the more modules use it, how many is under its name. A grey link is only components and tags
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.."
source bsh/ui/stats/modules.sh
module="" all=0 open=0
for arg in "$@"; do
    case ${arg} in
        --all) all=1 ;;
        --open) open=1 ;;
        -*) sed -n '2,/^[^#]/{/^#/p}' "$0"; exit 0 ;;
        *) module=${arg} ;;
    esac
done
command -v dot > /dev/null || { echo "graphviz isn't installed (dot)" >&2; exit 1; }

# the order they are imported in, each one's place in it
declare -A place=() users=()
count=0
while read -r name; do
    [[ -n ${place[${name}]:-} ]] || place[${name}]=$(( ++count ))
done < <(sed -nE 's|^ *#include "([a-z0-9_]+)/_\.h".*|\1|p' src/modules.h)
(( count )) || { echo "no modules in src/modules.h, build once or run bash bsh/devops/module_deps.sh --write" >&2; exit 1; }
links=$(modules_links "${module}")
[[ -n ${links} ]] || { echo "no module [${module}]" >&2; exit 1; }
while IFS=$'\t' read -r user provider rest; do
    users[${provider}]=$(( ${users[${provider}]:-0} + 1 ))
done <<< "$(modules_links)"
hidden=()
if [[ -z ${module} && ${all} == 0 ]]; then
    for name in "${!users[@]}"; do
        (( users[${name}] * 3 > count )) && hidden+=("${name}")
    done
fi
is_hidden() { [[ " ${hidden[*]:-} " == *" $1 "* ]]; }

down="" up="" against=()
declare -A drawn=()
while IFS=$'\t' read -r user provider kind rest; do
    is_hidden "${user}" || is_hidden "${provider}" && continue
    drawn[${user}]=1 drawn[${provider}]=1
    if (( ${place[${provider}]:-0} > ${place[${user}]:-0} )); then
        up+="${user} -> ${provider} [color=\"#d03030\", penwidth=2, constraint=false];"$'\n'
        against+=("${user} ${provider}")
    elif [[ ${kind} == ecs ]]; then
        down+="${user} -> ${provider} [color=\"#b8b8b8\"];"$'\n'
    else
        down+="${user} -> ${provider};"$'\n'
    fi
done <<< "${links}"
nodes=""
for name in "${!drawn[@]}"; do
    n=${users[${name}]:-0}
    fill="#eef3f8"
    [[ ${name} != "${module}" ]] || fill="#ffd24a"
    nodes+="${name} [label=\"${name}\\n${n}\", fontsize=$(( 11 + n / 3 )), fillcolor=\"${fill}\"];"$'\n'
done
mapfile -t hidden < <(printf '%s\n' "${hidden[@]:-}" | sort)
title="${#drawn[@]} modules, ${#against[@]} links against the import order"
[[ -z ${hidden[*]} ]] || title+="\\nused by over a third of them, not drawn: ${hidden[*]}"
# only the links with the order are thinned: without the others there's no loop, so what's left is always the same
graph="digraph modules { ${nodes} ${down} }"
[[ ${all} == 1 || -n ${module} ]] || graph=$(tred <<< "${graph}")
# every link at once: straight lines and little settling, graphviz takes minutes over curves
fast=(-Gdpi=90)
[[ ${all} == 0 || -n ${module} ]] || fast=(-Gsplines=line -Gnslimit=1 -Gnslimit1=1 -Gmclimit=0.2 -Gdpi=40)
mkdir -p out/modules
out=map
[[ ${all} == 0 ]] || out=all
out=out/modules/${module:-${out}}.png
dot -Tpng -o "${out}" "${fast[@]}" -Glabel="${title}" -Glabelloc=t -Gfontsize=22 -Gfontname=sans -Granksep=0.9 -Gnodesep=0.18 \
    -Nshape=box -Nstyle=rounded,filled -Ncolor="#7090a8" -Nfontname=sans -Ecolor="#50687c" -Earrowsize=0.6 <<< "${graph%\}*} ${up} }"
echo "> ${title//\\n/, }"
printf '%s\n' "${against[@]:-}" | sort | sed '/^$/d; s/ / uses /; s/^/  /'
echo "+ ${out}"
[[ ${open} == 0 ]] || xdg-open "${out}" > /dev/null 2>&1 &
