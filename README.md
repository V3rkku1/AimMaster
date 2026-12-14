# AimMaster

Desktop aim trainer. Mode: Gridshot (3 targets on a 3x3 grid, 60 s).

## Run (Windows)
```
pip install pygame-ce
python aimmaster.py
```
First run creates `settings.json`. Edit it:
- `valorant_sens`: your Valorant sensitivity. Same DPI + same number = same feel (0.07 deg per mouse count x sens, raw input).
- `width` / `height`: resolution, e.g. 1920 x 1440.
- `fov`: horizontal FOV, Valorant uses 103.
- `fps_cap`: 0 = uncapped.

Controls: left click shoot, R restart, ESC quit.

## Make an .exe
```
pip install pyinstaller
pyinstaller --onefile --noconsole aimmaster.py
```
