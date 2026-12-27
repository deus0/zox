# Modules: who uses whom (sourced by bsh/ui/stats.sh), from bsh/devops/module_deps.sh
#   a module uses another when it names one of its symbols, components or macros, tests included
#   a link is of one kind, the worst of the names in it, told by the line that declares each:
#     externs: a name of the other module declared by hand in this one's .c (an extern, a prototype), which hides the use
#     calls: functions, macros and C types. variables: globals, settings, tables, prefabs and #defines of a value
#     ecs: nothing but components and tags
#   not told apart: a component in a system's own query from one fetched from another entity (that is health_reach), a use in a
#   test from one in the game, a local named as another module's global, and what a macro makes (a component's own functions)

modules_note='a link is its worst kind: externs (declared by hand), calls (functions, macros, types),
  variables (globals, settings, #defines), ecs (components and tags only)'

# modules_links [module]: "user<TAB>provider<TAB>kind<TAB>externs<TAB>calls<TAB>variables<TAB>ecs" for each pair, the last four how many names
modules_links() {
    local -A externs=() calls=() variables=() ecs=() pairs=()
    local user provider kind pair rest
    while IFS=$'\t' read -r user provider kind rest; do
        [[ -z ${1:-} || ${user} == "$1" || ${provider} == "$1" ]] || continue
        pair=${user}$'\t'${provider}
        pairs[${pair}]=1
        case ${kind} in
            externs) externs[${pair}]=$(( ${externs[${pair}]:-0} + 1 )) ;;
            calls) calls[${pair}]=$(( ${calls[${pair}]:-0} + 1 )) ;;
            variables) variables[${pair}]=$(( ${variables[${pair}]:-0} + 1 )) ;;
            *) ecs[${pair}]=$(( ${ecs[${pair}]:-0} + 1 )) ;;
        esac
    done < <(bash bsh/devops/module_deps.sh --kinds)
    for pair in "${!pairs[@]}"; do
        kind=ecs
        [[ -z ${variables[${pair}]:-} ]] || kind=variables
        [[ -z ${calls[${pair}]:-} ]] || kind=calls
        [[ -z ${externs[${pair}]:-} ]] || kind=externs
        printf '%s\t%s\t%s\t%s\t%s\t%s\n' "${pair}" "${kind}" "${externs[${pair}]:-0}" "${calls[${pair}]:-0}" "${variables[${pair}]:-0}" "${ecs[${pair}]:-0}"
    done | sort
}

# modules_graph uses|used: a row for each module, its links in that direction: all, then by kind
modules_graph() {
    local -A all=() kinds=()
    local user provider kind rest name
    while IFS=$'\t' read -r user provider kind rest; do
        name=${user}
        [[ $1 == uses ]] || name=${provider}
        # both ends get a row, one with no links this way too
        : $(( all[${user}] += 0, all[${provider}] += 0 ))
        all[${name}]=$(( ${all[${name}]:-0} + 1 ))
        kinds[${name}/${kind}]=$(( ${kinds[${name}/${kind}]:-0} + 1 ))
    done < <(modules_links)
    for name in "${!all[@]}"; do
        printf '%s\t%s\t%s\t%s\t%s\t%s\n' "${name}" "${all[${name}]}" "${kinds[${name}/externs]:-0}" "${kinds[${name}/calls]:-0}" "${kinds[${name}/variables]:-0}" "${kinds[${name}/ecs]:-0}"
    done | LC_ALL=C sort
}

# modules_summary <rows> <title>: the links by kind, and how many modules there are of each count of them
modules_summary() {
    ui_facts modules "$(wc -l <<< "$1")" links "$(ui_sum 2 <<< "$1")" externs "$(ui_sum 3 <<< "$1")" \
        calls "$(ui_sum 4 <<< "$1")" variables "$(ui_sum 5 <<< "$1")" ecs "$(ui_sum 6 <<< "$1")"
    echo "${modules_note}"
    cut -f2 <<< "$1" | ui_buckets 1 3 10 30 | ui_spread --title "$2"
    echo
}

#: the modules used by most others, their links by kind: externs, calls, variables, ecs (slow)
modules_used() {
    local rows
    rows=$(modules_graph used)
    modules_summary "${rows}" 'modules by how many others use them'
    table --head 'module\tused by\texterns\tcalls\tvariables\tecs' --sort 2 --bar 2 <<< "${rows}"
}

#: the modules that use most others, their links by kind: externs, calls, variables, ecs (slow)
modules_uses() {
    local rows
    rows=$(modules_graph uses)
    modules_summary "${rows}" 'modules by how many others they use'
    table --head 'module\tuses\texterns\tcalls\tvariables\tecs' --sort 2 --bar 2 <<< "${rows}"
}

#: one module's links, what it uses and what uses it, each one's kind and how many names of each kind, the worst first [module] (slow)
modules_of() {
    [[ -n ${1:-} ]] || { echo "pick a module"; return 0; }
    local a b kind externs calls variables ecs
    echo "${modules_note}"
    # sorted here by the names of the worst kind, then the next: table sorts by one column, and leaves these as they are
    modules_links "$1" | sort -s -t $'\t' -k4,4nr -k5,5nr -k6,6nr -k7,7nr | while IFS=$'\t' read -r a b kind externs calls variables ecs; do
        if [[ ${a} == "$1" ]]; then a=uses; else b=${a}; a='used by'; fi
        printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "${a}" "${b}" "${kind}" "${externs}" "${calls}" "${variables}" "${ecs}"
    done | table --head 'direction\tmodule\tkind\texterns\tcalls\tvariables\tecs' --bar 5
}
