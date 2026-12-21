#!/bin/bash
set -eu
cd "$(dirname "$0")"
app="Kaze.app/Contents"
mkdir -p "$app/MacOS" "$app/Resources"
cp src/Kaze.metal "$app/Resources/"
cp assets/*.txt assets/*.pcm assets/*.png "$app/Resources/"
clang++ -std=c++20 -O3 -fobjc-arc -ffast-math -mmacosx-version-min=14.0 src/Main.mm -framework Cocoa -framework Metal -framework MetalKit -framework QuartzCore -framework GameController -framework AVFoundation -framework CoreText -o "$app/MacOS/Kaze"
if [[ ! -f "$app/Resources/Kaze.icns" || src/Icon.mm -nt "$app/Resources/Kaze.icns" ]]; then
  mkdir -p .build
  clang++ -std=c++20 -fobjc-arc src/Icon.mm -framework Cocoa -o .build/icon
  .build/icon "$app/Resources/Kaze.icns"
fi
cp src/Info.plist "$app/"
codesign --force --sign - "Kaze.app"
