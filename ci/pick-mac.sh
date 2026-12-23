#!/bin/bash
# Fördelar maskinerna på de Mac-servrar som svarar: ci/pick-mac.sh '["ad-6","mdl4"]'  ->  map={"ad-6":"macos-15","mdl4":"macos-26"}
set -euo pipefail
url="repos/$GITHUB_REPOSITORY/actions/runs/$GITHUB_RUN_ID/attempts/${GITHUB_RUN_ATTEMPT:-1}/jobs?per_page=100"
for _ in $(seq "${TRIES:-110}"); do
    # Väntetid per server som svarat: sekunder från kö till start, snabbast först. Långsammare än snabbast + 3 minuter = inte med.
    ready="$(gh api "$url" --jq '[.jobs[]|select((.name|startswith("Svarar ")) and .conclusion=="success")
        |{os:(.name|ltrimstr("Svarar ")|rtrimstr("?")),wait:((.started_at|fromdate)-(.created_at|fromdate))}]|sort_by(.wait)' || echo '[]')"
    # macos-15 har beprövad Xcode och går före macos-26 när den svarar i tid.
    if [ "$(jq length <<< "$ready")" -gt 0 ]; then
        jq -r '.[]|"::notice::\(.os) svarade efter \(.wait) s"' <<< "$ready"
        map="$(jq -cn --argjson m "$1" --argjson r "$ready" '[$r[]|select(.wait<=$r[0].wait+180)|.os] as $f|([$f[]|select(startswith("macos-15"))]|if length>0 then . else $f end) as $o|[$m|to_entries[]|{key:.value,value:$o[.key%($o|length)]}]|from_entries')"
        echo "map=$map" | tee -a "${GITHUB_OUTPUT:-/dev/null}"; exit 0
    fi
    sleep "${PAUSE:-30}"
done
echo "::error::Ingen Mac-server svarade. Försök igen senare: Re-run all jobs."; exit 1
