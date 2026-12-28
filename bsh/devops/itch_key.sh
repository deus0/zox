#!/usr/bin/env bash
set -euo pipefail
# saves an itch.io api key as a game's BUTLER_API_KEY secret, so its builds go to itch.io by themselves (doc/engine/devops.md)
#   bash bsh/devops/itch_key.sh <game>             asks for the key (it isn't shown), tries it at itch.io, saves it at github
#   bash bsh/devops/itch_key.sh <owner/repo>       another account's repo
#   bash bsh/devops/itch_key.sh <game> --codeberg  at codeberg instead, for its itch workflow started by hand
# Needs gh or fj logged in (bsh/android/keys.sh says how). Make a key at https://itch.io/user/settings/api-keys

usage() { sed -n '3,7s/^# \?//p' "$0" >&2; exit 2; }
repo="" host=github
for arg in "$@"; do
    case "${arg}" in
        --codeberg) host=codeberg ;;
        -*) usage ;;
        *) [[ -z "${repo}" ]] || usage; repo="${arg}" ;;
    esac
done
[[ "${repo}" =~ ^[A-Za-z0-9._-]+(/[A-Za-z0-9._-]+)?$ ]] || usage
[[ "${repo}" == */* ]] || { [[ ${host} == github ]] && repo="deus0/${repo}" || repo="deus/${repo}"; }

list_secrets() {
    if [[ ${host} == github ]]; then gh secret list --repo "${repo}"; else fj -H codeberg.org actions secrets -r "${repo}" list; fi
}
# before the key is asked for: a repo that isn't there or a login that's missing
list_secrets > /dev/null || { echo "ERROR: can't read the secrets of ${host}'s [${repo}]: is it there, are you logged in?" >&2; exit 1; }

[[ -t 0 ]] || { echo "ERROR: run it in a terminal, it asks for the key" >&2; exit 1; }
echo "> the itch.io key for ${host}'s [${repo}], from https://itch.io/user/settings/api-keys"
read -rsp "  paste it (nothing shows), then enter: " key
echo
key="${key//[[:space:]]/}"
[[ "${key}" =~ ^[A-Za-z0-9_-]+$ ]] || { echo "ERROR: that isn't a key, nothing saved" >&2; exit 1; }

# given to curl and gh by their stdin: a program's arguments can be read by others
answer="$(printf 'header = "Authorization: Bearer %s"\n' "${key}" |
    curl -s -m 30 -o /dev/null -w '%{http_code}' -K - https://api.itch.io/profile || true)"
case "${answer}" in
    200) echo "+ itch.io knows the key" ;;
    401|403) echo "ERROR: itch.io doesn't take that key, nothing saved" >&2; exit 1 ;;
    *) echo "ERROR: itch.io can't be asked now [${answer}], nothing saved" >&2; exit 1 ;;
esac
if [[ ${host} == github ]]; then
    printf '%s' "${key}" | gh secret set BUTLER_API_KEY --repo "${repo}" > /dev/null
else
    fj -H codeberg.org actions secrets -r "${repo}" create BUTLER_API_KEY "${key}" > /dev/null    # it reads no stdin
fi
list_secrets | grep -w BUTLER_API_KEY > /dev/null || { echo "ERROR: ${host} didn't save it" >&2; exit 1; }
echo "+ saved as BUTLER_API_KEY in ${host}'s [${repo}]"
