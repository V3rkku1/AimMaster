import math
from aimmaster import crosshair_hits, kill_points, YAW_PER_COUNT

# 1 target dead ahead, 1 at grid (2,0,10): yaw needed = atan(2/10)
assert crosshair_hits((0, 0, 10), 0, 0)
yaw = math.degrees(math.atan2(2, 10))
assert crosshair_hits((2, 0, 10), yaw, 0) and not crosshair_hits((2, 0, 10), 0, 0)
pitch = math.degrees(math.atan2(2, 10))
assert crosshair_hits((0, 2, 10), 0, pitch) and not crosshair_hits((0, 2, 10), 0, -pitch)
assert not crosshair_hits((0, 0, 10), 180, 0)  # behind
# Valorant: sens 0.4, 1600 dpi -> 0.028 deg/count -> 360 deg = 12857 counts
assert round(360 / (YAW_PER_COUNT * 0.4)) == 12857
assert kill_points(0.2, 1.0) > kill_points(0.8, 1.0) > kill_points(0.8, 0.5)
print("ok")
