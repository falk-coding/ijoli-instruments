#!/bin/bash
# Bestämmer vilka maskiner som ska byggas. Skriver till GITHUB_OUTPUT: linux (JSON-lista), full (JSON-lista: även Mac/Windows), release (JSON-lista).
#   Run workflow:                  valda maskiner på alla system, och release av dem som anges i rutan release
#   "Release ad-6, mdl4: text":    de maskinerna på alla system, och en release per maskin ("Release all" = alla)
#   annan push:                    Linux för de maskiner som ändrats (shared/ eller ci/ = alla). Bara text (.md) = ingenting.
source "$(dirname "$0")/lib.sh"
json() { tr ' ' '\n' <<< "$*" | sed '/^$/d' | jq -Rnc '[inputs]'; }
pick() { local w="${1//,/ }"; if [ "$w" = all ]; then all | xargs; else for x in $w; do all | grep -qx "$x" || { echo "Okänd maskin: $x" >&2; exit 1; }; done; echo $w; fi; }
linux=""; full=""; release=""
first="$(head -1 <<< "${MSG:-}")"
if [ -n "${IN_MACHINES:-}" ]; then full="$(pick "$IN_MACHINES")"; [ -z "${IN_RELEASE:-}" ] || release="$(pick "$IN_RELEASE")"
elif [[ "$first" =~ ^Release\ ([^:]+) ]]; then full="$(pick "${BASH_REMATCH[1]}")"; release="$full"
else
    files="$(git diff --name-only "${BEFORE:-}" HEAD 2>/dev/null || git ls-files)"
    files="$(grep -vE '\.(md|pdf)$|^packaging/|^\.github/workflows/' <<< "$files" || true)"
    if grep -qE '^(shared|ci)/' <<< "$files"; then linux="$(all | xargs)"
    else linux="$(sed -nE 's|^machines/([^/]+)/.*|\1|p' <<< "$files" | sort -u | xargs)"; fi
fi
linux="${full:-$linux}"
for x in $release; do
    grep -qw -- "$x" <<< "$full" || { echo "::error::$x ska släppas men byggs inte i den här körningen."; exit 1; }
    if gh api "repos/$GITHUB_REPOSITORY/releases/tags/$x-v$(version $x)" > /dev/null 2>&1; then echo "::error::$x $(version $x) är redan släppt. Höj VERSION i machines/$x/CMakeLists.txt."; exit 1; fi
done
printf 'linux=%s\nfull=%s\nrelease=%s\n' "$(json "$linux")" "$(json "$full")" "$(json "$release")" | tee -a "${GITHUB_OUTPUT:-/dev/null}"
