#!/bin/bash
# Bestämmer vilka maskiner som ska byggas. Skriver till GITHUB_OUTPUT: linux (JSON-lista), full (JSON-lista: även Mac/Windows), release (true/false).
#   Run workflow:                  valda maskiner på alla system
#   "Release ad-6, mdl4: text":    de maskinerna på alla system, och en release per maskin ("Release all" = alla)
#   annan push:                    Linux för de maskiner som ändrats (shared/ eller ci/ = alla). Bara text (.md) = ingenting.
source "$(dirname "$0")/lib.sh"
json() { tr ' ' '\n' <<< "$*" | sed '/^$/d' | jq -Rnc '[inputs]'; }
pick() { local w="${1//,/ }"; if [ "$w" = all ]; then all | xargs; else for x in $w; do all | grep -qx "$x" || { echo "Okänd maskin: $x" >&2; exit 1; }; done; echo $w; fi; }
linux=""; full=""; release="${IN_RELEASE:-false}"
first="$(head -1 <<< "${MSG:-}")"
if [ -n "${IN_MACHINES:-}" ]; then full="$(pick "$IN_MACHINES")"
elif [[ "$first" =~ ^Release\ ([^:]+) ]]; then full="$(pick "${BASH_REMATCH[1]}")"; release=true
else
    files="$(git diff --name-only "${BEFORE:-}" HEAD 2>/dev/null || git ls-files)"
    files="$(grep -vE '\.(md|pdf)$|^packaging/|^\.github/workflows/' <<< "$files" || true)"
    if grep -qE '^(shared|ci)/' <<< "$files"; then linux="$(all | xargs)"
    else linux="$(sed -nE 's|^machines/([^/]+)/.*|\1|p' <<< "$files" | sort -u | xargs)"; fi
fi
linux="${full:-$linux}"
if [ "$release" = true ]; then
    for x in $full; do
        if gh api "repos/$GITHUB_REPOSITORY/releases/tags/$x-v$(version $x)" > /dev/null 2>&1; then echo "::error::$x $(version $x) är redan släppt. Höj VERSION i machines/$x/CMakeLists.txt."; exit 1; fi
    done
fi
printf 'linux=%s\nfull=%s\nrelease=%s\n' "$(json "$linux")" "$(json "$full")" "$release" | tee -a "${GITHUB_OUTPUT:-/dev/null}"
