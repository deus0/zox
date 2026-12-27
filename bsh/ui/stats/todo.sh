# Todo: what is open in doc/todo (sourced by bsh/ui/stats.sh)

#: open items by file in doc/todo
todo_open() {
    local file rows
    rows=$(for file in doc/todo/*.md; do
        case ${file##*/} in done.md|_.md) continue ;; esac
        printf '%s\t%s\n' "${file##*/}" "$(grep -c '^- ' "${file}" || true)"
    done)
    ui_facts open "$(ui_sum 2 <<< "${rows}")" files "$(wc -l <<< "${rows}")"
    ui_stack --top 8 --title 'open items by file' <<< "${rows}"
    echo
    table --head 'file\titems' --sort 2 --bar 2 <<< "${rows}"
}
