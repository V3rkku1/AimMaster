#!/bin/sh
# Cross-compile AimMaster.exe from Linux and zip it for sharing. Needs mingw-w64, zip and raylib 5.5 win64 mingw release in $RAYLIB.
set -e
RAYLIB=${RAYLIB:-raylib-5.5_win64_mingw-w64}
x86_64-w64-mingw32-windres assets/app.rc -O coff -o app.res # icon (GLFW_ICON = window + taskbar) and file version info
x86_64-w64-mingw32-gcc -O2 -Wall src/main.c src/net.c app.res -o AimMaster.exe -I"$RAYLIB/include" -L"$RAYLIB/lib" \
  -lraylib -lopengl32 -lgdi32 -lwinmm -lws2_32 -lurlmon -static -mwindows
rm app.res
V=$(sed -n 's/#define VERSION "\(.*\)"/\1/p' src/main.c)
rm -rf dist && mkdir -p dist/AimMaster
cp AimMaster.exe assets/HOW-TO-PLAY.txt assets/MODDING.txt assets/weapons/CREDITS.txt dist/AimMaster/
for f in $(sed -n 's/^EMBED([a-z_0-9]*, "assets\/\([^"]*\)").*/\1/p' src/main.c); do mkdir -p "dist/AimMaster/data/$(dirname "$f")" && cp "assets/$f" "dist/AimMaster/data/$f"; done # moddable copies of the built-in files
(cd dist && zip -qr "AimMaster-$V-windows.zip" AimMaster && rm -r AimMaster)
echo "dist/AimMaster-$V-windows.zip"
