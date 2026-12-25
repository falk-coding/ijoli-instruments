#!/bin/bash
# Alla maskiner i en fil per system, med Install All: ut/all/ijoli-instruments-all-{mac,windows}.zip
source "$(dirname "$0")/lib.sh"
for x in $(all); do bash ci/fetch.sh "$x"; done
mkdir -p ut; bash packaging/make.sh in ut/all ijoli-instruments-all $(all)
for z in ut/all/*.zip; do echo "::notice::$(basename "$z"): $(du -h "$z" | cut -f1), $(unzip -Z1 "$z" | grep -cE 'Plugins/[^/]+/$') plugins"; done
