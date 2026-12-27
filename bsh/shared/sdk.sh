#!/usr/bin/env bash
# where the big build tools live: one folder on the pc, shared by every checkout, worktree and game (13gb if each had its own)
#  - android/: sdk, ndk, gradle, cache (shaderc, built once per ndk), tools (bsh/android/prepare.sh)
#  - web/: emsdk, playwright and its venv (bsh/devops/web.sh, bsh/tests/web_tst.sh)
#  - zox_sdk=<folder> puts it elsewhere, another drive's
# Sourced: source bsh/shared/sdk.sh

if [[ -z "${zox_sdk:-}" ]]; then
    if [[ -n "${LOCALAPPDATA:-}" ]] && command -v cygpath > /dev/null 2>&1; then
        zox_sdk="$(cygpath -u "${LOCALAPPDATA}")/zox_sdk"
    else
        zox_sdk="${HOME}/.local/share/zox_sdk"
    fi
fi
export zox_sdk
zox_sdk_android="${zox_sdk}/android"
zox_sdk_web="${zox_sdk}/web"

# removes a tool's folder (an old or half made one), only ever one inside zox_sdk
zox_sdk_remove() {
    [[ -e "$1" ]] || return 0
    local path base
    path="$(realpath -- "$1")"
    base="$(realpath -- "${zox_sdk}")"
    if [[ "${path}" != "${base}"/*/* ]]; then
        echo "!! [$1] isn't a tool in [${zox_sdk}], not removed"
        return 1
    fi
    find "${path}" -xdev -delete
}
