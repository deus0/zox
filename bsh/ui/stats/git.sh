# Git: what changes and how often (sourced by bsh/ui/stats.sh)

#: the files changed in most commits
git_files() {
    git log --name-only --pretty=format: | grep . | sort | uniq -c | sort -rn | sed -n 1,40p | while read -r n file; do
        printf '%s\t%s\n' "${n}" "${file}"
    done | table --head 'commits\tfile' --sort 1 --bar 1
}

#: commits by day, the last 30
git_days() {
    git log --since=30.days --pretty=%ad --date=short | sort | uniq -c | while read -r n day; do
        printf '%s\t%s\n' "${day}" "${n}"
    done | table --head 'day\tcommits' --sort -1 --bar 2
}

#: this week's lines added and removed by module
git_week() {
    local -A added=() removed=() files=() seen=()
    local numstat plus minus path module
    numstat=$(git log --since=7.days --numstat --pretty=format: | grep -P '^\d+\t\d+\t')
    while IFS=$'\t' read -r plus minus path module; do
        added[${module}]=$(( ${added[${module}]:-0} + plus )); removed[${module}]=$(( ${removed[${module}]:-0} + minus ))
        [[ -z ${seen[${path}]:-} ]] || continue
        seen[${path}]=1; files[${module}]=$(( ${files[${module}]:-0} + 1 ))
    done < <(paste <(cut -f1-3 <<< "${numstat}") <(cut -f3 <<< "${numstat}" | ui_module_of | sed -E '/^gam\//!s#/.*##'))
    for module in "${!added[@]}"; do
        printf '%s\t%s\t%s\t%s\t%s\n' "${module}" "${files[${module}]}" "${added[${module}]}" "${removed[${module}]}" \
            "$(( added[${module}] + removed[${module}] ))"
    done | table --head 'module\tfiles\tadded\tremoved\tchanged' --sort 5 --bar 5
}
