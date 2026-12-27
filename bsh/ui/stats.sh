#!/usr/bin/env bash
# A terminal menu of the project's stats: pick a category, then a stat, its numbers shown as you move
#   bash bsh/ui/stats.sh                       the menu (in a pipe: the list of stats)
#   bash bsh/ui/stats.sh list [category]       every stat: its name, category and what it shows
#   bash bsh/ui/stats.sh <stat> [module]       one stat printed, i.e. health_reach chunks, or in two words: health reach chunks
#   --sort N: by column N (minus for the other way), --color: colours in a pipe, a pipe gets none
#   menu: enter opens a stat full (q back), ctrl-s sorts by the next column, ctrl-o picks a module for the stats that take one,
#   esc goes back, ctrl-q quits. A (slow) stat runs once opened and is kept for the session. Nothing builds or runs the game
# Adding a stat is a function in a category file (bsh/ui/stats/<category>.sh) under a line #: what it shows ([module] it takes
# a module, (slow) it takes seconds), the list and the menu find it. Tables come from table (bsh/ui/shared/table.sh)
set -euo pipefail
cd "$(dirname "$0")/../.."
source bsh/find/pick.sh
source bsh/ui/shared/table.sh
source bsh/ui/shared/graphs.sh
for file in bsh/ui/stats/*.sh; do source "${file}"; done
me=bsh/ui/stats.sh
if [[ -z ${zox_color:-} ]]; then
    zox_color=0
    [[ -t 1 && -z ${NO_COLOR:-} ]] && zox_color=1
fi
export zox_color

# stat_files [category]: the category files, overview first
stat_files() {
    if [[ -n ${1:-} ]]; then echo "bsh/ui/stats/$1.sh"; return; fi
    echo bsh/ui/stats/overview.sh
    ls bsh/ui/stats/*.sh | grep -v /overview.sh
}

# stat_list [category]: a line each, tab between: name, category, what it shows
stat_list() {
    local file category line desc=''
    for file in $(stat_files "${1:-}"); do
        category=$(basename "${file}" .sh)
        while IFS= read -r line; do
            if [[ ${line} == '#: '* ]]; then desc=${line#'#: '}
            elif [[ -n ${desc} && ${line} =~ ^([a-z0-9_]+)\(\)\  ]]; then
                printf '%s\t%s\t%s\n' "${BASH_REMATCH[1]}" "${category}" "${desc}"; desc=''
            fi
        done < "${file}"
    done
}

# stat_desc <name>: what it shows, empty if there is no such stat
stat_desc() { stat_list | grep -m 1 "^$1"$'\t' | cut -f3 || true; }

# stat_categories: a line each: category, what it holds (its file's first line)
stat_categories() {
    local file
    for file in $(stat_files); do printf '%s\t%s\n' "$(basename "${file}" .sh)" "$(head -1 "${file}" | sed 's/^# //; s/ (sourced.*//')"; done
}

show_list() {
    if [[ ${zox_color} == 1 ]]; then
        { printf 'stat\tcategory\twhat it shows\n'; stat_list "$@"; } | table
    else
        stat_list "$@"
    fi
}

# plain: a menu list as it is for fzf (tab separated), or in columns that fit the screen for the numbered list without it
plain() { if command -v fzf > /dev/null; then cat; else expand -t 16 | cut -c1-"$(tput cols)"; fi; }

# state (the menu's): a folder of the sort column and the module chosen, and slow stats' output kept
state() { cat "${zox_state}/$1" 2> /dev/null || true; }

# run_stat <name> [module]: prints it, a slow one from the session's keep when it has run; with a state folder and
#   no keep yet and quick: false, it asks to be opened
run_stat() {
    local name=$1 module=${2:-} desc keep
    desc=$(stat_desc "${name}")
    [[ -n ${desc} ]] || { echo "no stat named ${name}, bash ${me} list shows them" >&2; return 1; }
    if [[ ${desc} == *'(slow)'* && -n ${zox_state:-} ]]; then
        keep="${zox_state}/keep_${name}_${module}_${zox_sort:-0}"
        if [[ ! -f ${keep} ]]; then
            if [[ ${zox_quick:-0} == 1 ]]; then echo "slow, enter runs it"; return 0; fi
            printf 'working on %s ...\n' "${name}" >&2
            "${name}" ${module:+"${module}"} > "${keep}.part" && cat "${keep}.part" > "${keep}"
        fi
        cat "${keep}"
    else
        "${name}" ${module:+"${module}"}
    fi
}

# menu_stat <name>: the stat with the menu's sort and module, for the preview (quick) or opened (paged)
menu_stat() {
    local name=$1 module='' desc
    desc=$(stat_desc "${name}")
    if [[ ${desc} == *'[module]'* ]]; then module=$(state module); fi
    zox_sort=$(state sort)
    export zox_sort
    case $2 in
        preview) zox_quick=1 run_stat "${name}" "${module}" ;;
        open)
            if [[ ${desc} == *'[module]'* && -z ${module} ]]; then pick_module; module=$(state module); fi
            local shown="${zox_state}/shown"
            zox_width=$(tput cols); export zox_width
            { ui_title "${name}${module:+ ${module}}: ${desc}"; run_stat "${name}" "${module}"; } > "${shown}" 2>&1 || true
            if command -v less > /dev/null; then less -R -S -P" ${name}   q back   space or arrows scroll " "${shown}" || true
            else cat "${shown}"; read -rsn1 -p 'any key: back' < /dev/tty || true; fi ;;
    esac
}

pick_module() {
    local choice
    choice=$(bash bsh/devops/module_deps.sh --list | plain | pick_line module "bash bsh/ui/stats.sh --preview-module {1}" --no-select-1 --layout=reverse --header='the module for the stats that take one' || true)
    [[ -z ${choice} ]] || printf '%s\n' "${choice%%[[:space:]]*}" > "${zox_state}/module"
}

header() {
    printf "enter open   ctrl-s sort: %s   ctrl-o module: %s   esc back   ctrl-q quit" "$(sort=$(state sort); (( sort )) && echo "column ${sort}" || echo by default)" "$(state module | grep . || echo none)"
}

menu() {
    zox_state=$(mktemp -d)
    export zox_state zox_pick=1
    trap 'rm -f -- "${zox_state}"/*; rmdir -- "${zox_state}"' EXIT
    echo 0 > "${zox_state}/sort"
    : > "${zox_state}/module"
    local category choice layout='down,65%' quit=(--bind "ctrl-q:execute-silent(touch ${zox_state}/quit)+abort")
    (( $(tput cols) >= 160 )) && layout='right,60%'
    while [[ ! -f ${zox_state}/quit ]]; do
        choice=$(stat_categories | plain | pick_line category "bash ${me} --color list {1}" --no-select-1 --layout=reverse "${quit[@]}" --preview-window="${layout}" || true)
        [[ -n ${choice} ]] || break
        category=${choice%%[[:space:]]*}
        while [[ ! -f ${zox_state}/quit ]]; do
            if command -v fzf > /dev/null; then
                stat_list "${category}" | cut -f1,3 | pick_line "${category}" "bash ${me} --preview {1}" --no-select-1 --layout=reverse \
                    --preview-window="${layout}" --header="$(header)" "${quit[@]}" \
                    --bind "enter:execute(bash ${me} --open {1})" \
                    --bind "ctrl-s:execute-silent(bash ${me} --next-sort)+transform-header(bash ${me} --header)+refresh-preview" \
                    --bind "ctrl-o:execute(bash ${me} --module)+transform-header(bash ${me} --header)+refresh-preview" > /dev/null || true
                break
            fi
            choice=$(stat_list "${category}" | cut -f1,3 | plain | pick_line "${category}" "" || true)
            [[ -n ${choice} ]] || break
            menu_stat "${choice%%[[:space:]]*}" open
        done
    done
}

while (( $# )); do
    case $1 in
        --sort) zox_sort=$2; export zox_sort; shift 2 ;;
        --color) zox_color=1; export zox_color; shift ;;
        --preview) menu_stat "$2" preview; exit 0 ;;
        --open) menu_stat "$2" open; exit 0 ;;
        --preview-module) bash bsh/stats/module.sh "$2" | sed -n 1,12p; exit 0 ;;
        --module) pick_module; exit 0 ;;
        --next-sort) echo $(( ($(state sort) + 1) % 7 )) > "${zox_state}/sort"; exit 0 ;;
        --header) header; exit 0 ;;
        *) break ;;
    esac
done

if (( ! $# )); then
    if [[ -t 1 && -t 0 ]]; then menu; else show_list; fi
    exit 0
fi
case $1 in
    list) shift; show_list "$@" ;;
    *)
        name=$1; shift
        if ! stat_list | cut -f1 | grep -qx "${name}" && (( $# )); then name=${name}_$1; shift; fi
        run_stat "${name}" "$@"
        ;;
esac
