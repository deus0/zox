# Helpers for bsh/ui/stats.sh and its categories (sourced): colours, text bars and aligned tables
#   - colours only when zox_color=1 (a terminal, set by stats.sh), bars are plain text so a pipe gets them too
#   - table: tab separated rows on stdin, the first the header, columns aligned, numbers to the right, the longest text cut to fit
#       table [--sort N] [--bar N]: N a column from 1 (minus for the other way), by default numbers largest first and text a to z,
#       zox_sort=N sorts by another; --head makes the header of rows that have none ("a\tb"); --bar N adds a bar for column N's number, largest = full
#   - an empty cell is fine, a cell never holds a tab
ui_color() { if [[ ${zox_color:-0} == 1 ]]; then printf '\e[%sm' "$1"; fi; }

# the width of the screen the output is for, 100 in a pipe
ui_width() {
    local w=${zox_width:-${FZF_PREVIEW_COLUMNS:-}}
    if [[ -z ${w} && -t 1 ]]; then w=$(tput cols 2> /dev/null || true); fi
    echo "${w:-100}"
}

# ui_bar <value> <largest> <width>: value / largest of width blocks, at least one when there is something
ui_bar() {
    local v=${1%%.*} max=${2%%.*} w=$3 n i s=''
    [[ ${v} =~ ^[0-9]+$ ]] || v=0
    (( max > 0 )) || max=1
    n=$(( v * w / max ))
    (( v > 0 && n == 0 )) && n=1
    for (( i = 0; i < n; i++ )); do s+='█'; done
    printf '%s' "${s}"
}

# ui_title <text>: a heading line
ui_title() { printf '%s%s%s\n' "$(ui_color 1)" "$1" "$(ui_color 0)"; }

# ui_split <line>: its tab separated cells in the array cells (declare it local first)
ui_split() {
    local s=$1$'\t'
    cells=()
    while [[ -n ${s} ]]; do cells+=("${s%%$'\t'*}"); s=${s#*$'\t'}; done
}

# ui_module_of: a filter, each path on stdin to its module (src/chunks/a.c is chunks, gam/zedit/a.c is gam/zedit)
ui_module_of() { sed -E 's#^[^/]+$#(root)#; s#^src/[^/]+$#(root)#; s#^(src/[^/]+|gam/[^/]+)/.*#\1#; s#^src/##'; }

table() {
    local sortdef=0 bar=0 head=
    while (( $# )); do
        case $1 in --sort) sortdef=$2; shift ;; --bar) bar=$2; shift ;; --head) head=$2; shift ;; esac
        shift
    done
    local sortcol=${zox_sort:-0} cell line flags
    (( sortcol != 0 )) || sortcol=$sortdef
    local -a rows cells hf w num all
    mapfile -t rows
    [[ -z ${head} ]] || rows=("$(printf %b "${head}")" "${rows[@]}")
    (( ${#rows[@]} )) || return 0
    ui_split "${rows[0]}"
    hf=("${cells[@]}")
    rows=("${rows[@]:1}")
    local nc=${#hf[@]} n=${#rows[@]} c r k=${sortcol#-}
    (( k >= 1 && k <= nc )) || { sortcol=$sortdef; k=${sortcol#-}; }
    for (( c = 0; c < nc; c++ )); do num[c]=1; done
    for (( r = 0; r < n; r++ )); do
        ui_split "${rows[r]}"
        for (( c = 0; c < nc; c++ )); do
            [[ ${cells[c]:-} =~ ^[-+]?[0-9]+([.][0-9]+)?%?$ ]] || num[c]=0
        done
    done
    if (( k >= 1 && n > 1 )); then
        if (( num[k-1] )); then flags='-g'; (( sortcol > 0 )) && flags+=' -r'
        else flags=''; (( sortcol < 0 )) && flags='-r'; fi
        mapfile -t rows < <(printf '%s\n' "${rows[@]}" | LC_ALL=C sort -s -t $'\t' -k"${k},${k}" ${flags})
        (( k >= 1 )) && (( sortcol != 0 )) && hf[k-1]+=" v"
    fi
    local maxbar=1 total=0 width
    for (( c = 0; c < nc; c++ )); do w[c]=${#hf[c]}; done
    for (( r = 0; r < n; r++ )); do
        ui_split "${rows[r]}"
        for (( c = 0; c < nc; c++ )); do
            cell=${cells[c]:-}
            all[r*nc+c]=${cell}
            (( ${#cell} > w[c] )) && w[c]=${#cell}
        done
        if (( bar )); then cell=${cells[bar-1]:-0}; cell=${cell%%.*}; cell=${cell#+}; [[ ${cell} =~ ^[0-9]+$ ]] && (( cell > maxbar )) && maxbar=${cell}; fi
    done
    width=$(ui_width)
    for (( c = 0; c < nc; c++ )); do total=$(( total + w[c] )); done
    total=$(( total + 2 * (nc - 1) ))
    local wi w2 cut
    while (( total > width )); do
        wi=-1; w2=12
        for (( c = 0; c < nc; c++ )); do
            (( num[c] == 0 && w[c] > 12 )) || continue
            if (( wi < 0 || w[c] > w[wi] )); then (( wi >= 0 && w[wi] > w2 )) && w2=${w[wi]}; wi=${c}
            elif (( w[c] > w2 )); then w2=${w[c]}; fi
        done
        (( wi >= 0 )) || break
        cut=$(( w[wi] - w2 )); (( cut > total - width )) && cut=$(( total - width )); (( cut >= 1 )) || cut=1
        w[wi]=$(( w[wi] - cut )); total=$(( total - cut ))
    done
    local barw=0
    if (( bar )); then
        barw=$(( width - total - 2 )); (( barw > 30 )) && barw=30
        (( barw >= 6 )) || barw=0
    fi
    # the header, then the rows
    local pad
    line=''
    for (( c = 0; c < nc; c++ )); do
        pad=$(( w[c] - ${#hf[c]} ))
        if (( num[c] )); then printf -v cell '%*s%s' "${pad}" '' "${hf[c]}"; else printf -v cell '%s%*s' "${hf[c]}" "${pad}" ''; fi
        line+="${cell}  "
    done
    line=${line%"${line##*[![:space:]]}"}
    printf '%s%s%s\n' "$(ui_color 1)" "${line}" "$(ui_color 0)"
    for (( r = 0; r < n; r++ )); do
        line=''
        for (( c = 0; c < nc; c++ )); do
            cell=${all[r*nc+c]}
            (( ${#cell} > w[c] )) && cell="${cell:0:w[c]-2}.."
            pad=$(( w[c] - ${#cell} ))
            if (( num[c] )); then printf -v cell '%*s%s' "${pad}" '' "${cell}"; else printf -v cell '%s%*s' "${cell}" "${pad}" ''; fi
            line+="${cell}  "
        done
        (( barw )) || line=${line%"${line##*[![:space:]]}"}
        if (( barw )); then
            cell=${all[r*nc+bar-1]}; cell=${cell#+}
            line+="$(ui_color 36)$(ui_bar "${cell}" "${maxbar}" "${barw}")$(ui_color 0)"
        fi
        printf '%s\n' "${line}"
    done
}
