#!/bin/bash
# Bygger, validerar och paketerar en maskin på Windows: ut/<maskin>-windows.zip
source "$(dirname "$0")/lib.sh" "$1"
cmake -S "machines/$m" -B "$build" -G "Visual Studio 17 2022" -A x64 -DIJOLI_TESTS=OFF
cmake --build "$build" --config Release --parallel
curl -sSL -o pluginval.zip "$pluginval_url/pluginval_Windows.zip"; 7z x -y pluginval.zip > /dev/null   # unzip finns inte på Windows-runnern
./pluginval.exe --strictness-level 10 --validate-in-process --timeout-ms 600000 --validate "$art/VST3/$name.vst3"
p="$m-windows"; mkdir -p "ut/$p"; cp -R "$art/VST3/$name.vst3" "ut/$p/"; extras windows "ut/$p"
(cd ut; 7z a -tzip "$p.zip" "$p" > /dev/null)
# Provkör installationsfilen, först som ny och sedan som uppdatering.
inst="$(cygpath "$COMMONPROGRAMFILES")/VST3/$name.vst3"
for i in 1 2; do
    cmd //c "ut\\$p\\Install.bat" < /dev/null | tee inst.txt
    grep -q "^Done!" inst.txt; diff -r "ut/$p/$name.vst3" "$inst"; [ ! -e "$inst.old" ]
done
