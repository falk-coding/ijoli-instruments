#!/bin/bash
# Varumärket heter ijoli instruments. Faller om det gamla namnet syns någonstans i det som levereras.
# Tillåtet: BUNDLE_ID (com.falkinstruments.*, får aldrig ändras) och shared/brand (hittar äldre versioners mapp).
cd "$(dirname "$0")/.."
hits="$(git grep -nIiE 'falk instruments|falkinstruments|falk[ -]log|falk-monogram|\bfalk[ax]?-[^c]|"falk\|' -- machines shared packaging tools ':!site' \
    | grep -v '^shared/brand/' | sed 's/com\.falkinstruments\.//g' | grep -iE 'falk instruments|falkinstruments|falk[ -]log|falk-monogram|\bfalk[ax]?-[^c]|"falk\|' \
    | grep -v 'or Documents/Falk Instruments if you used an earlier version' || true)"
[ -z "$hits" ] || { echo "Det gamla namnet finns kvar:"; echo "$hits" | cut -c1-200; exit 1; }
