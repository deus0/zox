# Code: how big it is, where, and how it changed (sourced by bsh/ui/stats.sh)
#   an entry is a function, the line above it (#: what it shows) is its list line: [module] in it takes a module, (slow) says it takes a while

# code_rows: bsh/stats/code.sh's module table as tab separated rows, header first (nothing is written)
code_rows() {
    bash bsh/stats/code.sh --no-report | sed -n '/^module /,/^total code/p' | grep -v '^total code' | sed -E 's/ +/\t/g'
}

#: size by module in lines of code, and its change since the baseline
code_size() {
    bash bsh/stats/code.sh --no-report | sed -n '1p;/^total code/p'
    code_rows | table --sort 2 --bar 2
}

#: tests against code by module, lines of each and how much tests are of code
code_tests() {
    local module code tests rest
    {
        printf 'module\tcode\ttests\ttests %%\n'
        code_rows | tail -n +2 | while IFS=$'\t' read -r module code tests rest; do
            (( code > 0 )) || continue
            printf '%s\t%s\t%s\t%s\n' "${module}" "${code}" "${tests}" "$(( tests * 100 / code ))"
        done
    } | table --sort 4 --bar 4
}

#: one module in depth, its groups and largest files [module]
code_module() {
    bash bsh/stats/module.sh "${1:-_}"
}

#: the whole source split by module, files functions macros (slow)
code_all() {
    local name f d l p t c b fn ex st in m rest
    bash bsh/stats/zox.sh --tsv | while IFS=$'\t' read -r name f d l p t c b fn ex st in m rest; do
        printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "${name}" "${f}" "${l}" "${p}" "${t}" "${fn}" "${m}"
    done | table --head 'module\tfiles\tlines\tcode\ttests\tfunctions\tmacros' --sort 4 --bar 4
}

#: the biggest files, code and comments
code_files() {
    local lines file
    bash bsh/stats/code.sh --no-report --files 40 | sed -n '/^biggest files/,/^$/p' | grep -E '^ +[0-9]+ ' | while read -r lines file; do
        printf '%s\t%s\t%s\n' "${lines}" "$(ui_module_of <<< "${file}")" "${file}"
    done | table --head 'lines\tmodule\tfile' --sort 1 --bar 1
}
