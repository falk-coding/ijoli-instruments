#!/bin/bash
# Skapar en GitHub-release per maskin med Mac- och Windows-filen: ci/release.sh '["ad-6","mdl4"]'
set -euo pipefail
list="$(jq -r '.[]' <<< "$1")"
for x in $list; do
    ( source "$(dirname "$0")/lib.sh" "$x"; bash ci/fetch.sh "$m"; v="$(version "$m")"
      pre=(); if [[ "$v" == 0.1.* ]]; then pre=(--prerelease); fi   # 0.1.x = testversion, inställningar kan ändras
      gh release create "$m-v$v" "in/$m-mac.zip" "in/$m-windows.zip" "${pre[@]}" --target "$GITHUB_SHA" --title "$name v$v" --notes "**Mac:** download **$m-mac.zip**, unzip and double-click **Install.command**
(first time: right-click → Open). Restart your DAW.

**Windows:** download **$m-windows.zip**, unzip and double-click **Install.bat**
(accept the administrator prompt). Restart your DAW." )
done
