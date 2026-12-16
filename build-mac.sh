#!/bin/sh
# Builds Tomcoonery.app with the Xcode command line tools (xcode-select --install).
# The app runs natively on Apple silicon and Intel Macs, macOS 10.13 and later.
set -e
cd "$(dirname "$0")"
ARCHS=${ARCHS:-"-arch arm64 -arch x86_64"}
FLAGS="$ARCHS -mmacosx-version-min=10.13 -Os -Wall -Wextra -Wno-missing-field-initializers"
APP=Tomcoonery.app

rm -rf build/mac "$APP"
mkdir -p build/mac "$APP/Contents/MacOS" "$APP/Contents/Resources"
for f in app den menu pet acts rig art gfx font words save synth; do
    clang $FLAGS -std=c11 -c "src/$f.c" -o "build/mac/$f.o"
done
clang $FLAGS -fno-objc-arc -c src/mac.m -o build/mac/mac.o
clang $ARCHS -mmacosx-version-min=10.13 -dead_strip build/mac/*.o -o "$APP/Contents/MacOS/Tomcoonery" \
    -framework Cocoa -framework QuartzCore -framework AVFoundation
strip -x "$APP/Contents/MacOS/Tomcoonery"
cp res/Info.plist "$APP/Contents/"
cp res/tomcoonery.icns "$APP/Contents/Resources/"
codesign --force --sign - "$APP"                      # ad-hoc: Apple silicon will not run unsigned code
echo "Built $APP"
