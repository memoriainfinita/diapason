#!/usr/bin/env bash
# SPDX-License-Identifier: AGPL-3.0-or-later
# Packs a macOS Release build into out/: a zip with the VST3, AU, CLAP and LV2 plugins and the
# application.
#   installer/package-macos.sh [version]
# Without a version it takes the one in CMakeLists.txt. Run from the repo root after building.
# Each bundle gets an ad-hoc signature (no Apple certificate), which Apple Silicon needs to load
# it. Not notarized: a Mac quarantines what it downloads, see the guide for how to lift it.
set -euo pipefail
version=${1:-$(sed -nE 's/^project\(diapason VERSION ([0-9.]+).*/\1/p' CMakeLists.txt)}
a=build/diapason_plugin_artefacts/Release
z=out/zip/diapason
rm -rf out/zip
mkdir -p "$z"
cp -R "$a/VST3/diapason.vst3" "$a/AU/diapason.component" "$a/CLAP/diapason.clap" "$a/LV2/diapason.lv2" \
      "$a/Standalone/diapason.app" "$z/"
cp -R LICENSE THIRD-PARTY-NOTICES.md licenses "$z/"

# without this text macOS refuses the application its input, and no validator opens it to notice
/usr/libexec/PlistBuddy -c "Print :NSMicrophoneUsageDescription" "$z/diapason.app/Contents/Info.plist"

for b in diapason.vst3 diapason.component diapason.clap diapason.app; do
    codesign --force --deep --sign - "$z/$b"
    codesign --verify --deep --strict "$z/$b"
done
# LV2 is a plain folder: sign each Mach-O file in it
find "$z/diapason.lv2" -type f | while read -r f; do
    if file -b "$f" | grep -q Mach-O; then
        codesign --force --sign - "$f"
        codesign --verify --strict "$f"
    fi
done

# the architectures of every binary and the oldest macOS it runs on, as a record in the log
find "$z" -type f -perm -u+x | while read -r f; do
    if file -b "$f" | grep -q Mach-O; then
        echo "${f#"$z"/}: $(lipo -archs "$f"), macOS $(vtool -show-build "$f" | awk '/minos/ {print $2}' | sort -u | xargs)"
    fi
done

ditto -c -k --keepParent "$z" "out/diapason-$version-macos.zip"
ls -l out/*.zip
