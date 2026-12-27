# Tests: how many by module and how long they take (sourced by bsh/ui/stats.sh), timings from doc/stats/tests.md

#: test files by module
tests_files() {
    find src gam -path '*/tst/*' -name '*.c' | ui_module_of | sort | uniq -c | while read -r n module; do
        printf '%s\t%s\n' "${module}" "${n}"
    done | table --head 'module\ttest files' --sort 2 --bar 2
}

#: the slowest tests in the last full run, their seconds
tests_slowest() {
    local name seconds rest
    sed -n 's/^| `\([a-z0-9_]*\)` | \([0-9.]*\) | [A-Za-z]* | \([0-9-]*\) | \([a-z]*\) |$/\1\t\2\t\3\t\4/p' doc/stats/tests.md |
        sed -n 1,40p | table --head 'test\tseconds\tmeasured\ton' --sort 2 --bar 2
}

#: how many tests take how long
tests_speed() {
    sed -n 's/^| \(under [0-9]*s\|[0-9-]*s\|over [0-9]*s\) | \([0-9]*\) | \([0-9.]*\) |$/\1\t\2\t\3/p' doc/stats/tests.md | table --head 'a test takes\ttests\tminutes' --sort 0 --bar 3
}
