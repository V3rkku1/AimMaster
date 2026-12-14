# AimMaster

3D first-person aim trainer in C + raylib. Mode: Gridshot (3 targets on a 3x3 grid, 60 s).
Gun model, synthesized sounds, animated start menu, in-game settings.

## Play (Windows)
Download `AimMaster.exe` and run it. Settings are saved to `settings.txt` next to the exe.

- **Valorant sens**: same number + same mouse DPI = same feel (0.07 deg per mouse count x sens, raw mouse input).
- **Resolution**: e.g. `1920x1440`. Fullscreen switches the monitor mode, like Valorant.
- **FOV**: horizontal, Valorant uses 103.

Controls: left click shoot, R restart round, ESC menu.

## Build
Linux cross-compile (needs `mingw-w64` and the raylib 5.5 `win64_mingw-w64` release):
```
RAYLIB=path/to/raylib-5.5_win64_mingw-w64 ./build.sh
```
Windows: same `gcc` command from `build.sh` inside w64devkit.
Check: `AimMaster.exe --selftest`.
