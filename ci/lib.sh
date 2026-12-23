# Gemensamt för byggskripten. Används: source ci/lib.sh <maskin>
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
all() { grep -v '^#' ci/machines.txt | cut -d'|' -f1; }
version() { sed -nE 's/^project\([A-Za-z0-9_]+ VERSION ([0-9.]+).*/\1/p' "machines/$1/CMakeLists.txt"; }
if [ -n "${1:-}" ]; then
    m="$1"
    row="$(grep "^$m|" ci/machines.txt | tr -d '\r')" || { echo "Okänd maskin: $m"; exit 1; }
    IFS='|' read -r _ target name autype code <<< "$row"
    build="build/$m"; art="$build/${target}_artefacts/Release"
fi
pluginval_url="https://github.com/Tracktion/pluginval/releases/latest/download"
# Paketmappen: pluginen, installationsfilerna, licenser och eventuell manual.
extras() {   # system, mapp
    cp "machines/$m/packaging/$1/"* "$2/"
    cp "machines/$m/licenses/"* "$2/" 2>/dev/null || true
    cp "machines/$m/docs/"*.pdf "$2/" 2>/dev/null || true
}
