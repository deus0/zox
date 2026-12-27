# Code: how big it is, where, and how it changed (sourced by bsh/ui/stats.sh)
#   an entry is a function, the line above it (#: what it shows) is its list line: [module] in it takes a module, (slow) says it takes a while
#   it prints a summary (bsh/ui/shared/graphs.sh) of its rows, then its table of the same rows

# code_rows: bsh/stats/code.sh's output (stdin) as tab separated module rows, header first
code_rows() {
    sed -n '/^module /,/^total code/p' | grep -v '^total code' | sed -E 's/ +/\t/g'
}

#: size by module in lines of code, and its change since the baseline
code_size() {
    local out rows total tests change
    out=$(bash bsh/stats/code.sh --no-report)
    rows=$(code_rows <<< "${out}")
    total=$(ui_sum 2 <<< "${rows#*$'\n'}")
    tests=$(ui_sum 3 <<< "${rows#*$'\n'}")
    change=$(sed -n 's/^total code [0-9]* (\(.*\))$/\1/p' <<< "${out}")
    ui_facts code "${total}" tests "${tests} ($(ui_pct "${tests}" "${total}") of code)" change "${change:-none}" modules "$(( $(wc -l <<< "${rows}") - 1 ))"
    cut -f1,2 <<< "${rows#*$'\n'}" | ui_stack --top 8 --title 'code by module'
    echo
    table --sort 2 --bar 2 <<< "${rows}"
}

#: tests against code by module, lines of each and how much tests are of code
code_tests() {
    local rows module code tests rest
    rows=$(code_rows <<< "$(bash bsh/stats/code.sh --no-report)" | tail -n +2 | while IFS=$'\t' read -r module code tests rest; do
        (( code > 0 )) || continue
        printf '%s\t%s\t%s\t%s\n' "${module}" "${code}" "${tests}" "$(( tests * 100 / code ))"
    done)
    ui_facts code "$(ui_sum 2 <<< "${rows}")" tests "$(ui_sum 3 <<< "${rows}")" modules "$(wc -l <<< "${rows}")"
    cut -f4 <<< "${rows}" | ui_buckets --unit % 25 50 100 | ui_spread --title 'modules by tests as a share of their code'
    echo
    table --head 'module\tcode\ttests\ttests %' --sort 4 --bar 4 <<< "${rows}"
}

#: one module in depth, its groups and largest files [module]
code_module() {
    bash bsh/stats/module.sh "${1:-_}"
}

#: the whole source split by module, files functions macros (slow)
code_all() {
    local rows name f d l p t c b fn ex st in m rest
    rows=$(bash bsh/stats/zox.sh --tsv | while IFS=$'\t' read -r name f d l p t c b fn ex st in m rest; do
        [[ ${name} == src || ${name} == gam ]] && name+='/(root)'
        printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "${name}" "${f}" "${l}" "${p}" "${t}" "${fn}" "${m}"
    done)
    ui_facts files "$(ui_sum 2 <<< "${rows}")" lines "$(ui_sum 3 <<< "${rows}")" code "$(ui_sum 4 <<< "${rows}")" tests "$(ui_sum 5 <<< "${rows}")" functions "$(ui_sum 6 <<< "${rows}")"
    cut -f1,4 <<< "${rows}" | ui_stack --top 8 --title 'code by module, src and gam'
    echo
    table --head 'module\tfiles\tlines\tcode\ttests\tfunctions\tmacros' --sort 4 --bar 4 <<< "${rows}"
}

#: the biggest files, code and comments
code_files() {
    local rows lines file all
    all=$(bash bsh/stats/code.sh --no-report --files 100000 | sed -n '/^biggest files/,/^$/p' | grep -E '^ +[0-9]+ ')
    ui_facts files "$(wc -l <<< "${all}")" biggest "$(sed -n '1s/^ *\([0-9]*\) .*/\1/p' <<< "${all}") lines"
    sed -E 's/^ *([0-9]+) .*/\1/' <<< "${all}" | ui_buckets 50 100 200 400 800 | ui_spread --title 'files by lines, code and comments'
    echo
    rows=$(sed -n 1,40p <<< "${all}" | while read -r lines file; do
        printf '%s\t%s\t%s\n' "${lines}" "$(ui_module_of <<< "${file}")" "${file}"
    done)
    table --head 'lines\tmodule\tfile' --sort 1 --bar 1 <<< "${rows}"
}
