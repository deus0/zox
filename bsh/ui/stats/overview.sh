# Overview: the project's health on one screen, from the quick stats (sourced by bsh/ui/stats.sh)

#: size, tests, reach, commits and open todos on one screen
overview() {
    local out rows total tests change reach week
    ui_title 'size'
    out=$(bash bsh/stats/code.sh --no-report)
    rows=$(code_rows <<< "${out}" | tail -n +2)
    total=$(ui_sum 2 <<< "${rows}"); tests=$(ui_sum 3 <<< "${rows}")
    change=$(sed -n 's/^total code [0-9]* (\(.*\))$/\1/p' <<< "${out}")
    ui_facts code "${total}" tests "${tests} ($(ui_pct "${tests}" "${total}") of code)" change "${change:-none}"
    cut -f1,2 <<< "${rows}" | ui_stack --top 6
    echo
    ui_title 'reach, a system fetching an entity not its own row'
    reach=$(health_places reach / | sed -E 's/:[0-9]+ .*//' | ui_module_of | sort | uniq -c | sort -rn | while read -r n module; do printf '%s\t%s\n' "${module}" "${n}"; done)
    ui_facts reaches "$(ui_sum 2 <<< "${reach}")" modules "$(wc -l <<< "${reach}")"
    ui_stack --top 6 <<< "${reach}"
    echo
    ui_title 'commits'
    week=$(git_day_rows 14)
    ui_facts 'this week' "$(tail -n 7 <<< "${week}" | ui_sum 2)" 'the week before' "$(head -n 7 <<< "${week}" | ui_sum 2)"
    ui_columns --height 3 <<< "${week}"
    echo
    ui_title 'tests and todo'
    ui_facts 'test files' "$(find src gam -path '*/tst/*' -name '*.c' | wc -l)" 'open todo items' "$(cat $(ls doc/todo/*.md | grep -v '/done.md\|/_.md') | grep -c '^- ')"
}
