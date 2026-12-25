#!/bin/bash
# Installs SH-812 (ijoli instruments) – VST3 + AU – for the current user and removes the
# macOS quarantine flag so your DAW can load the plugin. No admin rights needed.
set -e
cd "$(dirname "$0")"

VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"

stop() { echo ""; echo "$1"; echo ""; read -n 1 -s -r -p "Press any key to close."; exit 1; }
if [ ! -d "SH-812.vst3" ] || [ ! -d "SH-812.component" ]; then
    stop "Can't find SH-812.vst3 and SH-812.component next to this file. Unzip the whole archive again and run Install.command from that folder."
fi
mkdir -p "$VST3_DIR" "$AU_DIR"

echo "Installing SH-812 …"
# Copy first, then swap: if something goes wrong the version you already have stays.
put() { rm -rf "${2:?}/.$1.new"; cp -R "$1" "$2/.$1.new" && rm -rf "${2:?}/$1" && mv "$2/.$1.new" "$2/$1"; }
put "SH-812.vst3" "$VST3_DIR" && put "SH-812.component" "$AU_DIR" || stop "The copy failed. Check that the disk is not full, close your DAW and try again."
xattr -dr com.apple.quarantine "$VST3_DIR/SH-812.vst3" "$AU_DIR/SH-812.component" 2>/dev/null || true

# Make macOS rescan Audio Units.
killall -9 AudioComponentRegistrar 2>/dev/null || true

echo ""
echo "Done!"
echo "  VST3: $VST3_DIR/SH-812.vst3"
echo "  AU:   $AU_DIR/SH-812.component"
echo ""
echo "Restart your DAW. SH-812 is under Instruments → ijoli instruments → SH-812."
echo "Logic/GarageBand use AU; others (Reason, Ableton, Cubase …) use VST3."
echo ""
read -n 1 -s -r -p "Press any key to close."
