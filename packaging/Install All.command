#!/bin/bash
# Installs every ijoli instruments plugin in the Plugins folder (VST3 + AU) for the current user. No admin rights needed.
cd "$(dirname "$0")" || exit 1
VST3="${HOME:?}/Library/Audio/Plug-Ins/VST3"
AU="${HOME:?}/Library/Audio/Plug-Ins/Components"
mkdir -p "$VST3" "$AU"
echo "ijoli instruments - installing"
echo ""
failed=0
# Copy first, then swap: if something goes wrong the version you already have stays.
put() { rm -rf "${2:?}/.$1.new"; cp -R "Plugins/$1" "$2/.$1.new" && rm -rf "${2:?}/$1" && mv "$2/.$1.new" "$2/$1"; }
for p in Plugins/*.vst3; do
    n="$(basename "$p" .vst3)"
    if [ ! -d "Plugins/$n.vst3" ] || [ ! -d "Plugins/$n.component" ]; then
        echo "  No plugins found. Unzip the whole archive first."; failed=1; continue
    fi
    if put "$n.vst3" "$VST3" && put "$n.component" "$AU"; then
        xattr -dr com.apple.quarantine "$VST3/$n.vst3" "$AU/$n.component" 2>/dev/null
        echo "  $n: installed"
    else
        echo "  $n: FAILED"; failed=1
    fi
done
killall -9 AudioComponentRegistrar 2>/dev/null
echo ""
if [ $failed = 0 ]; then
    echo "Done! Restart your DAW."
    echo "Ableton Live: Browser > Plug-Ins > VST3 > ijoli instruments."
    echo "Missing? Settings > Plug-Ins, hold Option and click Rescan."
else
    echo "Something went wrong, see above. Check that the disk is not full, close your DAW and try again."
fi
echo ""
read -n 1 -s -r -p "Press any key to close."
