#!/bin/sh
# Cross-compile AimMaster.exe from Linux. Needs mingw-w64 and raylib 5.5 win64 mingw release in $RAYLIB.
RAYLIB=${RAYLIB:-raylib-5.5_win64_mingw-w64}
x86_64-w64-mingw32-gcc -O2 -Wall src/main.c -o AimMaster.exe -I"$RAYLIB/include" -L"$RAYLIB/lib" \
  -lraylib -lopengl32 -lgdi32 -lwinmm -static -mwindows
