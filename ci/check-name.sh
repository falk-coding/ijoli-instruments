#!/bin/bash
# Varumärket heter ijoli instruments. Faller om det gamla namnet finns någonstans, i text eller kod.
# Undantag: GitHub-kontots namn i länkar, den här filen och CLAUDE.md.
cd "$(dirname "$0")/.."
hits="$(git grep -nIi falk -- ':!ci/check-name.sh' ':!CLAUDE.md' | sed 's/falk-coding//g' | grep -i falk || true)"
files="$(git ls-files | grep -i falk || true)"
[ -z "$hits$files" ] || { echo "Det gamla namnet finns kvar:"; printf '%s\n' "$hits" "$files" | cut -c1-200; exit 1; }
