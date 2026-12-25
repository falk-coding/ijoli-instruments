#!/bin/bash
# Installs FX-1 (ijoli instruments) – VST3 + AU – for the current user and removes the
# macOS quarantine flag so your DAW can load the plugin. No admin rights needed.
set -e
cd "$(dirname "$0")"

VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"

stop() { echo ""; echo "$1"; echo ""; read -n 1 -s -r -p "Press any key to close."; exit 1; }
if [ ! -d "FX-1.vst3" ] || [ ! -d "FX-1.component" ]; then
    stop "Can't find FX-1.vst3 and FX-1.component next to this file. Unzip the whole archive again and run Install.command from that folder."
fi
mkdir -p "$VST3_DIR" "$AU_DIR"

echo "Installing FX-1 …"
# Copy first, then swap: if something goes wrong the version you already have stays.
put() { rm -rf "${2:?}/.$1.new"; cp -R "$1" "$2/.$1.new" && rm -rf "${2:?}/$1" && mv "$2/.$1.new" "$2/$1"; }
put "FX-1.vst3" "$VST3_DIR" && put "FX-1.component" "$AU_DIR" || stop "The copy failed. Check that the disk is not full, close your DAW and try again."
xattr -dr com.apple.quarantine "$VST3_DIR/FX-1.vst3" "$AU_DIR/FX-1.component" 2>/dev/null || true

# Make macOS rescan Audio Units.
killall -9 AudioComponentRegistrar 2>/dev/null || true

echo ""
echo "Done!"
echo "  VST3: $VST3_DIR/FX-1.vst3"
echo "  AU:   $AU_DIR/FX-1.component"
echo ""
echo "Restart your DAW. FX-1 is in the browser under Plug-Ins → ijoli instruments. Put it after an instrument or on an audio track."
echo "Logic/GarageBand use AU; others (Reason, Ableton, Cubase …) use VST3."
echo ""
read -n 1 -s -r -p "Press any key to close."
