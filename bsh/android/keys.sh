#!/usr/bin/env bash
set -euo pipefail
# android signing keys, a game's made once in ~/.config/zox_keys, reused by every signed build (bsh/android/build.sh)
#   bash bsh/android/keys.sh [game ..]           makes each one's keystore and password if they don't exist (bsh/shared/game.sh's
#                                                if none is named, all is every key there is)
#     --github[=owner/repo]                      and saves them as github secrets, so ci signs with the same key
#     --codeberg[=owner/repo]                    as codeberg's, both at once is fine
#     --check                                    only says which are saved there, makes and saves nothing
#   a secret's name: ANDROID_KEYSTORE and ANDROID_KEYSTORE_PASSWORD in the game's own repo (zoxel's, or one named as the
#   game), another game's end in its name: ANDROID_KEYSTORE_<GAME> ..
#   needs, once: github  sudo pacman -S github-cli, then gh auth login
#                codeberg  sudo pacman -S forgejo-cli, then fj auth add-token -H codeberg.org (a token of
#                          codeberg.org/user/settings/applications, repository read and write)
# back up both files: a lost key means installed apks can't be updated, only reinstalled

source "$(dirname "${BASH_SOURCE[0]}")/../shared/game.sh"
keystore_dir="${HOME}/.config/zox_keys"
github="" codeberg="" check=0 games=()
for arg in "$@"; do
    case "${arg}" in
        --github) github="deus0/zoxel" ;;
        --github=*) github="${arg#*=}" ;;
        --codeberg) codeberg="deus/zoxel" ;;
        --codeberg=*) codeberg="${arg#*=}" ;;
        --check) check=1 ;;
        --*) echo "ERROR: no option [${arg}], see the top of bsh/android/keys.sh"; exit 1 ;;
        all) for file in "${keystore_dir}"/*.keystore; do [[ -f "${file}" ]] && games+=("$(basename "${file}" .keystore)"); done ;;
        *) games+=("${arg}") ;;
    esac
done
((${#games[@]})) || games=("${zox_game_name}")

make_key() {    # game
    local keystore_path="${keystore_dir}/$1.keystore" password_path="${keystore_dir}/$1.password" password
    mkdir -p "${keystore_dir}"
    chmod 700 "${keystore_dir}"
    if [[ ! -f "${password_path}" ]]; then
        head -c 32 /dev/urandom | base64 > "${password_path}"
        chmod 600 "${password_path}"
        echo "+ Created keystore password [${password_path}]"
    fi
    password="$(head -n 1 "${password_path}")"
    [[ -z "${password}" ]] && { echo "ERROR: empty password file [${password_path}]"; exit 1; }
    if [[ ! -f "${keystore_path}" ]]; then
        keytool -genkeypair -keystore "${keystore_path}" -storepass "${password}" -keypass "${password}" \
            -alias "$1" -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=${1^}"
        chmod 600 "${keystore_path}"
        echo "+ Created keystore [${keystore_path}], back it up with its password"
    else
        echo "- Keystore found [${keystore_path}]"
    fi
}

list_secrets() {    # host repo: their names
    if [[ $1 == github ]]; then
        gh secret list --repo "$2" | cut -f1
    else
        fj -H codeberg.org actions secrets -r "$2" list | sed 's/.*) //'
    fi
}

save_secret() {     # host repo name, its value on stdin
    if [[ $1 == github ]]; then
        gh secret set "$3" --repo "$2" > /dev/null
    else
        fj -H codeberg.org actions secrets -r "$2" create "$3" "$(cat)" > /dev/null
    fi
}

# each game's two secrets saved to a host's repo (not with --check), then looked for in its list
missing=0
push_keys() {       # host repo
    local tool=gh login="gh auth login" saved game suffix name
    [[ $1 == codeberg ]] && tool=fj && login="fj auth add-token -H codeberg.org"
    command -v "${tool}" > /dev/null || { echo "ERROR: $1 needs ${tool}, see the top of bsh/android/keys.sh"; exit 1; }
    list_secrets "$1" "$2" > /dev/null || { echo "ERROR: can't read the secrets of $1 [$2], logged in? ${login}"; exit 1; }
    if ((!check)); then
        for game in "${games[@]}"; do
            suffix=""
            [[ "${game}" != "${2##*/}" ]] && suffix="_${game^^}"
            base64 -w0 "${keystore_dir}/${game}.keystore" | save_secret "$1" "$2" "ANDROID_KEYSTORE${suffix}"
            head -n 1 "${keystore_dir}/${game}.password" | tr -d '\n' | save_secret "$1" "$2" "ANDROID_KEYSTORE_PASSWORD${suffix}"
        done
    fi
    saved="$(list_secrets "$1" "$2")"
    echo "> $1 [$2]"
    for game in "${games[@]}"; do
        suffix=""
        [[ "${game}" != "${2##*/}" ]] && suffix="_${game^^}"
        for name in "ANDROID_KEYSTORE${suffix}" "ANDROID_KEYSTORE_PASSWORD${suffix}"; do
            if grep -qx "${name}" <<< "${saved}"; then echo "  saved    ${name}"; else echo "  MISSING  ${name}"; missing=1; fi
        done
    done
}

if ((!check)); then
    for game in "${games[@]}"; do make_key "${game}"; done
fi
[[ -n "${github}" ]] && push_keys github "${github}"
[[ -n "${codeberg}" ]] && push_keys codeberg "${codeberg}"
exit "${missing}"
