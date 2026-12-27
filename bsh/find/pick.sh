# pick_line <prompt> <preview command, {} its line> [fzf options]: one of stdin's lines (name, tab, the rest) to stdout, sourced by
#   bsh/find/ (module, system, observer) and bsh/ui/stats.sh (whose options add keys and a header)
#   in a terminal: a list to type into and pick from (fzf, or bash's numbered list without it, which ignores the options)
#   not in one (a script, a pipe): every line as it is, no question; zox_pick=1 asks anyway, i.e. line="$(zox_pick=1 bash ..)"
pick_line() {
    local prompt="$1" preview="$2"
    shift 2
    if [[ (! -t 1 && "${zox_pick:-0}" != 1) || ! -t 2 ]]; then
        cat
    elif command -v fzf > /dev/null; then
        fzf --delimiter=$'\t' --prompt="${prompt}> " --preview="${preview}" --preview-window=down,60% --select-1 --exit-0 "$@"
    else
        local lines line
        mapfile -t lines
        PS3="${prompt} (a number): "
        select line in "${lines[@]}"; do [[ -n "${line}" ]] && { echo "${line}"; break; }; done < /dev/tty
    fi
}
