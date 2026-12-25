#!/bin/bash
# Lägger ihop flera maskiner till en fil per system, med ett installationsprogram som tar allt i mappen Plugins.
# Kör: make.sh <mapp med ad-6-mac.zip, ad-6-windows.zip, ...> <ny utmapp> <filnamn> ad-6 sh-812 mdl4 ls-40 ...
# Versionerna läses ur pluginen (Mac-filens Info.plist).
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"; in="$(cd "$1" && pwd)"; mkdir "$2"; out="$(cd "$2" && pwd)"; file="$3"; shift 3
versions=""
for s in "$@"; do
    v="$(unzip -p "$in/$s-mac.zip" "*.vst3/Contents/Info.plist" | tr -d '\n' | sed -nE 's|.*<key>CFBundleShortVersionString</key>[^<]*<string>([^<]*)</string>.*|\1|p')"
    n="$(grep -i "^$s " "$here/machines.txt" | cut -d" " -f1)"
    [ -n "$v" ] && [ -n "$n" ] || { echo "FEL: hittar inte version eller namn för $s"; exit 1; }
    versions="${versions:+$versions, }$n ver.$v"
done
for os in mac windows; do
    top="ijoli instruments - $os"; w="$out/work-$os"; mkdir -p "$w/$top/Plugins"
    for s in "$@"; do
        mkdir "$w/$s"; unzip -q "$in/$s-$os.zip" -d "$w/$s"
        find "$w/$s" -name __MACOSX -prune -o \( -name '*.vst3' -o -name '*.component' \) -type d -print -prune | while read -r p; do cp -R "$p" "$w/$top/Plugins/"; done
        grep -i "^$s " "$here/machines.txt" >> "$w/list.txt"
        find "$w/$s" -name 'LICENSE*' -exec cp {} "$w/$top/" \;
    done
    want=$#; script="Install All.bat"
    if [ $os = mac ]; then want=$(( $# * 2 )); script="Install All.command"; fi
    n=$(ls "$w/$top/Plugins" | wc -l)
    if [ "$n" != $want ]; then echo "FEL: $n plugins i $os, skulle vara $want"; exit 1; fi
    cp "$here/$script" "$w/$top/"
    { sed "s/@VERSIONS@/$versions/" "$here/README-$os.txt"; echo; cat "$w/list.txt"; } > "$w/$top/READ ME FIRST.txt"
    if [ $os = windows ]; then sed -i 's/$/\r/' "$w/$top/READ ME FIRST.txt"; fi
    (cd "$w" && zip -qry -9 "$out/$file-$os.zip" "$top")
done
ls -l "$out"
