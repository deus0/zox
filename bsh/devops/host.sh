#!/usr/bin/env bash
# the machine the scripts run on, and helpers that work the same on each
#   source bsh/devops/host.sh
# host_os: linux or windows (git bash / msys). git bash has no zip, and its tar has no zstd, nor has the tar of
#   an older windows: the helpers write zips with windows' own (bsdtar) and read zstd with cmake, which every build there has

is_windows_host() {
    case "$(uname -s)" in
        MINGW*|MSYS*|CYGWIN*) return 0 ;;
        *) return 1 ;;
    esac
}

host_os="linux"
is_windows_host && host_os="windows"

# what a program built for this machine ends in
host_exe=""
is_windows_host && host_exe=".exe"

# the compiler for programs the scripts themselves run: HOST_CC, else the first one here (winlibs has gcc and no cc)
host_cc() {
    local name
    for name in ${HOST_CC:+"${HOST_CC}"} cc gcc clang; do
        if command -v "${name}" > /dev/null 2>&1; then
            echo "${name}"
            return 0
        fi
    done
    echo "ERROR: no c compiler found (cc, gcc or clang), or set HOST_CC" >&2
    return 1
}

# link_folder <target, from the link's folder> <link>: a symlink, on windows a junction (no admin or developer mode),
#   as git bash's own ln -s copies a folder there. an old copy in the link's place is set aside, not deleted. a link wsl's bash
#   made is made again: git bash follows it, make and gcc don't ("no rule to make target")
link_folder() {
    local target="$1" link="$2"
    if [[ -d "${link}" && ! -L "${link}" ]]; then
        if [[ -e "${link}.copied" ]]; then
            echo "ERROR: [${link}] is a folder where a link goes, and [${link}.copied] is there already" >&2
            return 1
        fi
        echo "+ Setting aside the copied folder [${link}] as [${link}.copied]"
        mv "${link}" "${link}.copied"
    fi
    if [[ ${host_os} != "windows" ]]; then
        ln -sfn "${target}" "${link}"
        return
    fi
    target="$(cd "$(dirname "${link}")" && realpath "${target}")"
    if [[ -L "${link}" ]] && [[ $(MSYS2_ARG_CONV_EXCL='*' cmd.exe /d /c if exist "$(cygpath -w "$(dirname "${link}")")\\$(basename "${link}")\\*" echo seen) != seen* ]]; then
        rm -f -- "${link}"
    fi
    if [[ -L "${link}" ]]; then
        [[ "$(realpath -m "${link}")" == "${target}" ]] && return 0
        echo "ERROR: [${link}] links to [$(readlink "${link}")] instead of [${target}], remove that link" >&2
        return 1
    fi
    MSYS2_ARG_CONV_EXCL='*' cmd.exe /d /c mklink /J "$(cygpath -w "$(dirname "${link}")")\\$(basename "${link}")" \
        "$(cygpath -w "${target}")" > /dev/null
}

# host_path <path>: as a program built for this machine reads it (C:/.. on windows)
host_path() {
    if [[ ${host_os} == "windows" ]]; then cygpath -m "$1"; else echo "$1"; fi
}

# bmp_to_png <from> <to>: with magick, on windows without it its own drawing library
bmp_to_png() {
    if command -v magick > /dev/null 2>&1; then
        magick "$1" "$2"
        return
    fi
    [[ ${host_os} == "windows" ]] || { echo "ERROR: magick is needed for a png" >&2; return 1; }
    powershell.exe -NoProfile -Command "Add-Type -AssemblyName System.Drawing; \$b = [Drawing.Image]::FromFile('$(host_path "$1")'); \$b.Save('$(host_path "$2")', [Drawing.Imaging.ImageFormat]::Png); \$b.Dispose()"
}

# the samples (sam/<kind>/<name>/_.c) are named by their last folder, so one name is one sample
#   sample_names       each name, one a line, in the order of the folders. fails if two folders share one
#   find_sample <name> its folder, i.e. sam/ui/button. fails if there's none
sample_names() {
    local names
    names=$(printf '%s\n' sam/*/*/_.c | sed 's|^sam/[^/]*/\([^/]*\)/_\.c$|\1|')
    [[ ${names} != 'sam/*/*/_.c' ]] || return 0
    printf '%s\n' "${names}"
    [[ -z $(sort <<< "${names}" | uniq -d) ]] || { echo "!! two samples are named [$(sort <<< "${names}" | uniq -d | tr '\n' ' ')]" >&2; return 1; }
}
find_sample() {
    local file
    for file in sam/*/"$1"/_.c; do
        [[ -f ${file} ]] && { dirname "${file}"; return 0; }
    done
    return 1
}

# a sample is built as a game: linked in gam/, as a game in a project of its own is. A link to where the
#   sample was before is made again
link_sample() {
    local folder
    [[ ! -f "gam/$1/_.c" ]] && folder=$(find_sample "$1") || return 0
    link_folder "../${folder}" "gam/$1"
}

# lock_file <file> [--try]: one script at a time has it, till it ends however it does. The others wait, or with --try fail
#   - flock where there is one. git bash has none: a folder there, <file>.d/<pid>, gone as the script exits
#   - a killed script's folder is taken by the next, its pid is gone: only one of those waiting can remove that name, so
#     none takes a lock that's just been taken
#   - a script with an EXIT trap of its own sets it after, with unlock_files in it
held_locks=()
unlock_files() {
    local lock
    for lock in "${held_locks[@]}"; do
        rmdir "${lock}/$$" "${lock}" 2> /dev/null || true
    done
}
lock_file() {
    local lock="$1" try="${2:-}" owner told=0
    if command -v flock > /dev/null; then
        local lock_fd       # its number only, it's open till the script ends
        exec {lock_fd}> "${lock}" || return 1
        flock -n "${lock_fd}" && return 0
        [[ ${try} == --try ]] && return 1
        echo "waiting for another run on ${lock}"
        flock "${lock_fd}"
        return
    fi
    until mkdir "${lock}.d" 2> /dev/null; do
        [[ -d "$(dirname "${lock}")" ]] || { echo "!! no folder for [${lock}]" >&2; return 1; }
        owner=$(ls "${lock}.d" 2> /dev/null)
        if [[ -z ${owner} ]]; then
            # just being taken or let go of, unless it's old: killed right then. rmdir only takes an empty one
            [[ -n $(find "${lock}.d" -maxdepth 0 -mmin +1 2> /dev/null) ]] && rmdir "${lock}.d" 2> /dev/null
        elif ! kill -0 "${owner}" 2> /dev/null; then
            rmdir "${lock}.d/${owner}" 2> /dev/null && rmdir "${lock}.d" 2> /dev/null
            continue
        elif [[ ${try} == --try ]]; then
            return 1
        elif [[ ${told} == 0 ]]; then
            echo "waiting for another run on ${lock} (process ${owner})"
            told=1
        fi
        sleep 0.2
    done
    mkdir "${lock}.d/$$" || return 1
    held_locks+=("${lock}.d")
    trap unlock_files EXIT
}

# host_path <path>: whole, as a program built here reads it: c:/.. on windows, git bash's /c/.. is only its own
host_path() {
    if [[ ${host_os} == "windows" ]]; then
        cygpath -m "$(realpath -- "$1")"
    else
        realpath -- "$1"
    fi
}

windows_tar() {
    "$(cygpath -u "${SYSTEMROOT}")/System32/tar.exe" "$@"
}

# extract_zst <archive> <into> [paths in it]
extract_zst() {
    local archive="$1" into="$2"
    shift 2
    if [[ ${host_os} == "windows" ]]; then
        cmake -E chdir "$(cygpath -m "$(realpath "${into}")")" cmake -E tar xf "$(cygpath -m "$(realpath "${archive}")")" "$@"
    else
        tar --zstd -xf "${archive}" -C "${into}" "$@"
    fi
}

# zip_folders <zip> <folder> <what in it> [<folder> <what in it>]...
#   each pair is zipped from inside its folder, so paths in the zip start at <what in it>
zip_folders() {
    local zip="$1"
    shift
    if [[ ${host_os} == "windows" ]]; then
        # bsdtar can't append to a zip, so one call. each -C is absolute: bsdtar takes a relative one from the last
        local args=()
        while [[ $# -ge 2 ]]; do
            args+=(-C "$(cygpath -w "$(realpath "$1")")" "$2")
            shift 2
        done
        windows_tar -a -L -cf "$(cygpath -w "$(realpath -m "${zip}")")" "${args[@]}"
    else
        local zip_path
        zip_path="$(realpath -m "${zip}")"
        while [[ $# -ge 2 ]]; do
            (cd "$1" && zip -q -r "${zip_path}" "$2")
            shift 2
        done
    fi
}
