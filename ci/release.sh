#!/bin/bash
# Skapar en GitHub-release per maskin med Mac- och Windows-filen: ci/release.sh '["ad-6","mdl4"]'
set -euo pipefail
list="$(jq -r '.[]' <<< "$1")"
for x in $list; do
    ( source "$(dirname "$0")/lib.sh" "$x"; v="$(version "$m")"
      # Finns den redan (omkörning efter ett fel halvvägs): gå vidare till nästa maskin.
      if gh release view "$m-v$v" >/dev/null 2>&1; then echo "::notice::$m-v$v finns redan"; exit 0; fi
      FROM_THIS_RUN=1 bash ci/fetch.sh "$m"   # släpp exakt det som just testades
      pre=(); if [[ "$v" == 0.[12].* ]]; then pre=(--prerelease); fi   # 0.1.x och 0.2.x = testversion, inställningar kan ändras
      gh release create "$m-v$v" "in/$m-mac.zip" "in/$m-windows.zip" "${pre[@]}" --target "$GITHUB_SHA" --title "$name v$v" --notes "**Free beta:** works until 28 February 2027.

**Mac:** download **$m-mac.zip**, unzip and double-click **Install.command**
(macOS says no? System Settings → Privacy & Security → Open Anyway). Restart your DAW.

**Windows:** download **$m-windows.zip**, unzip and double-click **Install.bat**
(Windows protected your PC? More info → Run anyway. Then accept the administrator prompt). Restart your DAW." )
done
