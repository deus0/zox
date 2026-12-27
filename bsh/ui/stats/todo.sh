# Todo: what is open in doc/todo (sourced by bsh/ui/stats.sh)

#: open items by file in doc/todo
todo_open() {
    local file
    for file in doc/todo/*.md; do
        case ${file##*/} in done.md|_.md) continue ;; esac
        printf '%s\t%s\n' "${file##*/}" "$(grep -c '^- ' "${file}" || true)"
    done | table --head 'file\titems' --sort 2 --bar 2
}
