#!/bin/bash
# Bygger, signerar (ad hoc), validerar och paketerar en maskin på Mac: ut/<maskin>-mac.zip
source "$(dirname "$0")/lib.sh" "$1"
cmake -S "machines/$m" -B "$build" -G Xcode -DIJOLI_TESTS=OFF
cmake --build "$build" --config Release --parallel -- -quiet
vst="$art/VST3/$name.vst3"; au="$art/AU/$name.component"
for b in "$vst" "$au"; do codesign --force --deep --sign - "$b"; codesign --verify --verbose "$b"; done
lipo "$vst/Contents/MacOS/$name" -verify_arch arm64 x86_64
curl -sSL -o pluginval.zip "$pluginval_url/pluginval_macOS.zip"; unzip -qo pluginval.zip
./pluginval.app/Contents/MacOS/pluginval --strictness-level 10 --validate-in-process --timeout-ms 600000 --validate "$vst"
mkdir -p ~/Library/Audio/Plug-Ins/Components; cp -R "$au" ~/Library/Audio/Plug-Ins/Components/
killall -9 AudioComponentRegistrar || true
sleep 3
auval -v "$autype" "$code" Ijol
p="ut/$m-mac"; mkdir -p "$p"; cp -R "$vst" "$au" "$p/"; extras mac "$p"; chmod +x "$p/Install.command"
ditto -c -k --sequesterRsrc --keepParent "$p" "ut/$m-mac.zip"
