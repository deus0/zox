# Tests: how many by module and how long they take in CI (sourced by bsh/ui/stats.sh)

#: test files by module
tests_files() {
    local rows
    rows=$(find src gam -path '*/tst/*' -name '*.c' | ui_module_of | sort | uniq -c | while read -r n module; do
        printf '%s\t%s\n' "${module}" "${n}"
    done)
    ui_facts 'test files' "$(ui_sum 2 <<< "${rows}")" modules "$(wc -l <<< "${rows}")"
    ui_stack --top 8 --title 'test files by module' <<< "${rows}"
    echo
    table --head 'module\ttest files' --sort 2 --bar 2 <<< "${rows}"
}

# tests_times: every test's name and seconds in CI's last run of master, tab between, slowest first
#   from the tests release its report job uploads, kept an hour in tst/; no connection: the last one kept
tests_times() {
    local kept=tst/ci_results.tsv
    mkdir -p tst
    if [[ ! -f ${kept} || -n $(find "${kept}" -mmin +60) ]]; then
        if curl -fsSL -m 20 -o "${kept}.part" https://github.com/deus0/zoxel/releases/download/tests/results.tsv; then
            mv "${kept}.part" "${kept}"
        elif [[ ! -f ${kept} ]]; then echo "no test times: CI's results can't be reached" >&2; return 1
        fi
    fi
    cut -f1,2 "${kept}" | grep -P '^[^\t]+\t[0-9.]+$' | sort -t $'\t' -k2,2nr
}

#: the slowest tests in CI's last run, their seconds (slow)
tests_slowest() {
    local rows
    rows=$(tests_times)
    ui_facts tests "$(wc -l <<< "${rows}")" 'over 10s' "$(cut -f2 <<< "${rows}" | grep -c '^[0-9][0-9]' || true)"
    echo
    sed -n 1,40p <<< "${rows}" | table --head 'test\tseconds' --sort 2 --bar 2
}

#: how many tests take how long in CI's last run, and how much of its time they take (slow)
tests_speed() {
    local times rows name seconds hundredths i
    local -a labels=('under 1s' 1-3s 3-5s 5-10s 10-20s 'over 20s') bounds=(100 300 500 1000 2000) count=(0 0 0 0 0 0) sum=(0 0 0 0 0 0)
    times=$(tests_times)
    while IFS=$'\t' read -r name seconds; do
        printf -v hundredths '%.2f' "${seconds}"
        hundredths=$(( 10#${hundredths/./} ))
        for (( i = 0; i < 5; i++ )); do (( hundredths < bounds[i] )) && break; done
        count[i]=$(( count[i] + 1 )); sum[i]=$(( sum[i] + hundredths ))
    done <<< "${times}"
    rows=$(for i in "${!labels[@]}"; do printf '%s\t%s\t%s.%s\n' "${labels[i]}" "${count[i]}" $(( sum[i] / 6000 )) $(( sum[i] % 6000 / 600 )); done)
    cut -f1,2 <<< "${rows}" | ui_stack --ordered --title 'tests by how long each takes'
    cut -f1,3 <<< "${rows}" | ui_stack --ordered --title 'minutes of the run by how long each test takes'
    echo
    table --head 'a test takes\ttests\tminutes' --sort 0 --bar 3 <<< "${rows}"
}
