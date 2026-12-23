#!/bin/bash
# Hämtar senaste bygget av en maskin till in/: ci/fetch.sh <maskin>   (kräver GH_TOKEN)
source "$(dirname "$0")/lib.sh" "$1"; mkdir -p in
where="repos/$GITHUB_REPOSITORY/actions/artifacts"
[ -z "${FROM_THIS_RUN:-}" ] || where="repos/$GITHUB_REPOSITORY/actions/runs/$GITHUB_RUN_ID/artifacts"
for os in mac windows; do
    [ -f "in/$m-$os.zip" ] && continue
    read -r id sha <<< "$(gh api "$where?name=$m-$os&per_page=20" --jq '[.artifacts[]|select(.expired|not)]|sort_by(.created_at)|last|"\(.id) \(.workflow_run.head_sha[0:7])"')"
    [ "$id" != null ] || { echo "::error::Inget bygge av $m för $os. Kör Run workflow för $m."; exit 1; }
    gh api "repos/$GITHUB_REPOSITORY/actions/artifacts/$id/zip" > hamtad.zip; unzip -qo hamtad.zip -d in; rm hamtad.zip
    echo "::notice::$m-$os från $sha"
done
