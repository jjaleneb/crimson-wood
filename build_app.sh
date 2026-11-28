#!/bin/bash
# builds Crimson Wood.app into ~/Applications so it opens with a double-click

set -e
cd "$(dirname "$0")"

app="$HOME/Applications/Crimson Wood.app"

# compile

clang++ -std=c++17 -O2 ascii3d.cpp -o ascii3d $(pkg-config --cflags --libs raylib)

# fresh bundle

rm -rf "$app"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources/sounds"
cp ascii3d "$app/Contents/MacOS/CrimsonWood"

# models and textures

cp *.glb "$app/Contents/Resources/"
cp knight_basecolor.png "$app/Contents/Resources/" 2>/dev/null || true

# sounds, skipping a .wav when a smaller .ogg of it exists

for f in sounds/*.wav sounds/*.ogg sounds/*.mp3; do
    [ -e "$f" ] || continue
    base="${f%.*}"

    if [[ "$f" == *.wav && -e "$base.ogg" ]]; then continue; fi

    cp "$f" "$app/Contents/Resources/sounds/"
done

# app info

cat > "$app/Contents/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleName</key><string>Crimson Wood</string>
    <key>CFBundleDisplayName</key><string>Crimson Wood</string>
    <key>CFBundleIdentifier</key><string>com.jalene.crimsonwood</string>
    <key>CFBundleExecutable</key><string>CrimsonWood</string>
    <key>CFBundlePackageType</key><string>APPL</string>
    <key>CFBundleVersion</key><string>1.0</string>
    <key>NSHighResolutionCapable</key><true/>
</dict>
</plist>
PLIST

# local signature so macos will launch it

codesign --force --deep -s - "$app" >/dev/null 2>&1 || true

echo "built $app"
