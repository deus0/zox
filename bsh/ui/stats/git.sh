# Git: what changes and how often (sourced by bsh/ui/stats.sh)

#: the files changed in most commits
git_files() {
    git log --name-only --pretty=format: | grep . | sort | uniq -c | sort -rn | sed -n 1,40p | while read -r n file; do
        printf '%s\t%s\n' "${n}" "${file}"
    done | table --head 'commits\tfile' --sort 1 --bar 1
}

# git_day_rows <days>: "day<TAB>commits" for each of the last days, oldest first, none as 0
git_day_rows() {
    local -A count=()
    local n day i
    while read -r n day; do count[${day}]=${n}; done < <(git log --since="$1".days --pretty=%ad --date=short | sort | uniq -c)
    for (( i = $1 - 1; i >= 0; i-- )); do
        day=$(date -d "-${i} days" +%F)
        printf '%s\t%s\n' "${day}" "${count[${day}]:-0}"
    done
}

#: commits by day, the last 30
git_days() {
    local rows busiest
    rows=$(git_day_rows 30)
    busiest=$(sort -t $'\t' -k2,2nr <<< "${rows}" | sed -n 1p)
    ui_facts commits "$(ui_sum 2 <<< "${rows}")" 'a day' "$(( $(ui_sum 2 <<< "${rows}") / 30 ))" busiest "${busiest%%$'\t'*} (${busiest#*$'\t'})"
    ui_columns --title 'commits a day' <<< "${rows}"
    echo
    table --head 'day\tcommits' --sort -1 --bar 2 <<< "${rows}"
}

#: this week's lines added and removed by module
git_week() {
    local -A added=() removed=() files=() seen=()
    local numstat plus minus path module rows
    numstat=$(git log --since=7.days --numstat --pretty=format: | grep -P '^\d+\t\d+\t')
    while IFS=$'\t' read -r plus minus path module; do
        added[${module}]=$(( ${added[${module}]:-0} + plus )); removed[${module}]=$(( ${removed[${module}]:-0} + minus ))
        [[ -z ${seen[${path}]:-} ]] || continue
        seen[${path}]=1; files[${module}]=$(( ${files[${module}]:-0} + 1 ))
    done < <(paste <(cut -f1-3 <<< "${numstat}") <(cut -f3 <<< "${numstat}" | ui_module_of | sed -E '/^gam\//!s#/.*##'))
    rows=$(for module in "${!added[@]}"; do
        printf '%s\t%s\t%s\t%s\t%s\n' "${module}" "${files[${module}]}" "${added[${module}]}" "${removed[${module}]}" \
            "$(( added[${module}] + removed[${module}] ))"
    done)
    ui_facts added "$(ui_sum 3 <<< "${rows}")" removed "$(ui_sum 4 <<< "${rows}")" files "${#seen[@]}" modules "${#added[@]}"
    sort -t $'\t' -k5,5nr <<< "${rows}" | sed -n 1,8p | cut -f1,3,4 | ui_spread --title 'added and removed, the most changed modules'
    echo
    table --head 'module\tfiles\tadded\tremoved\tchanged' --sort 5 --bar 5 <<< "${rows}"
}
