# AimMaster - Gridshot. Skipped: game engine, OpenGL, 3D models (targets on a flat wall only need a projection).
import json, math, os, random, sys
import pygame

YAW_PER_COUNT = 0.07  # Valorant: degrees turned per mouse count at sens 1.0
HERE = os.path.dirname(os.path.abspath(sys.argv[0]))
SETTINGS_FILE = os.path.join(HERE, "settings.json")
DEFAULTS = {"valorant_sens": 0.4, "width": 1920, "height": 1440, "fullscreen": True, "fov": 103, "fps_cap": 0, "round_seconds": 60}

WALL_Z, SPACING, RADIUS = 10.0, 2.0, 0.5  # 3x3 grid of spots, 3 targets alive


def load_settings():
    s = dict(DEFAULTS)
    if os.path.exists(SETTINGS_FILE):
        with open(SETTINGS_FILE) as f:
            s.update(json.load(f))
    with open(SETTINGS_FILE, "w") as f:
        json.dump(s, f, indent=2)
    return s


def to_camera(p, yaw, pitch):
    """World point -> camera space. yaw + looks right, pitch + looks up (degrees)."""
    y, pt = math.radians(yaw), math.radians(pitch)
    x1 = p[0] * math.cos(y) - p[2] * math.sin(y)
    z1 = p[0] * math.sin(y) + p[2] * math.cos(y)
    y2 = p[1] * math.cos(pt) - z1 * math.sin(pt)
    z2 = p[1] * math.sin(pt) + z1 * math.cos(pt)
    return x1, y2, z2


def crosshair_hits(p, yaw, pitch, r=RADIUS):
    x, y, z = to_camera(p, yaw, pitch)
    return z > 0 and x * x + y * y <= r * r


def kill_points(ttk, acc):
    # shortcut: Aim Lab's real Gridshot formula is not public; this approximates it (faster kills + accuracy = more points).
    return round((100 + 200 * max(0.0, 1 - ttk)) * acc)


GRID = [((c - 1) * SPACING, (1 - r) * SPACING, WALL_Z) for r in range(3) for c in range(3)]


class Game:
    def __init__(self, s):
        self.s = s
        self.w, self.h = s["width"], s["height"]
        self.f = (self.w / 2) / math.tan(math.radians(s["fov"]) / 2)  # fixed horizontal FOV like Valorant
        self.font = pygame.font.SysFont("consolas", max(18, self.h // 40), bold=True)
        self.big = pygame.font.SysFont("consolas", max(36, self.h // 14), bold=True)
        self.state = "menu"
        self.reset()

    def reset(self):
        self.yaw = self.pitch = 0.0
        self.targets = random.sample(GRID, 3)
        self.score = self.hits = self.shots = 0
        self.ttks = []
        self.t0 = self.last_kill = pygame.time.get_ticks() / 1000

    def shoot(self, now):
        self.shots += 1
        for t in self.targets:
            if crosshair_hits(t, self.yaw, self.pitch):
                self.hits += 1
                ttk = now - self.last_kill
                self.last_kill = now
                self.ttks.append(ttk)
                self.score += kill_points(ttk, self.hits / self.shots)
                free = [g for g in GRID if g not in self.targets]
                self.targets[self.targets.index(t)] = random.choice(free)
                return

    def project(self, p):
        x, y, z = to_camera(p, self.yaw, self.pitch)
        if z <= 0.1:
            return None
        return (self.w / 2 + self.f * x / z, self.h / 2 - self.f * y / z, z)

    def draw(self, scr, now):
        scr.fill((28, 30, 36))
        e = SPACING * 1.8
        corners = [self.project((x, y, WALL_Z + RADIUS)) for x, y in ((-e, e), (e, e), (e, -e), (-e, -e))]
        if all(corners):
            pygame.draw.polygon(scr, (48, 52, 62), [c[:2] for c in corners])
        for t in self.targets:
            pr = self.project(t)
            if pr:
                sx, sy, z = pr
                rad = max(1, int(self.f * RADIUS / z))
                pygame.draw.circle(scr, (0, 190, 255), (sx, sy), rad)
                pygame.draw.circle(scr, (140, 230, 255), (sx - rad * 0.3, sy - rad * 0.3), max(1, rad // 3))
        cx, cy = self.w // 2, self.h // 2
        pygame.draw.rect(scr, (0, 255, 0), (cx - 2, cy - 2, 4, 4))
        left = max(0.0, self.s["round_seconds"] - (now - self.t0))
        acc = self.hits / self.shots * 100 if self.shots else 100
        hud = f"SCORE {self.score}   TIME {left:4.1f}   KILLS {self.hits}   ACC {acc:.1f}%"
        scr.blit(self.font.render(hud, True, (240, 240, 240)), (20, 20))

    def text_screen(self, scr, lines):
        scr.fill((18, 20, 24))
        y = self.h // 4
        for i, line in enumerate(lines):
            img = (self.big if i == 0 else self.font).render(line, True, (240, 240, 240))
            scr.blit(img, (self.w // 2 - img.get_width() // 2, y))
            y += img.get_height() + 16

    def results(self):
        acc = self.hits / self.shots * 100 if self.shots else 0
        ttk = sum(self.ttks) / len(self.ttks) * 1000 if self.ttks else 0
        return [f"SCORE {self.score}", f"Kills {self.hits}   Accuracy {acc:.1f}%   Avg time-to-kill {ttk:.0f} ms",
                f"Kills/sec {self.hits / self.s['round_seconds']:.2f}", "", "Click to play again   |   ESC to quit"]


def main():
    if sys.platform == "win32":
        import ctypes
        ctypes.windll.user32.SetProcessDPIAware()  # stop Windows scaling from changing resolution
    s = load_settings()
    pygame.init()
    flags = pygame.FULLSCREEN if s["fullscreen"] else 0
    scr = pygame.display.set_mode((s["width"], s["height"]), flags)
    pygame.display.set_caption("AimMaster - Gridshot")
    pygame.event.set_grab(True)
    pygame.mouse.set_visible(False)
    pygame.mouse.set_relative_mode(True)  # raw mouse counts, no Windows acceleration -> same feel as Valorant
    g, clock = Game(s), pygame.time.Clock()
    deg = YAW_PER_COUNT * s["valorant_sens"]
    menu = ["GRIDSHOT", f"Valorant sens {s['valorant_sens']}   {s['width']}x{s['height']}   FOV {s['fov']}",
            "Edit settings.json to change", "", "Click to start   |   ESC to quit"]
    while True:
        now = pygame.time.get_ticks() / 1000
        for e in pygame.event.get():
            if e.type == pygame.QUIT or (e.type == pygame.KEYDOWN and e.key == pygame.K_ESCAPE):
                return
            if g.state == "play" and e.type == pygame.MOUSEMOTION:
                g.yaw += e.rel[0] * deg
                g.pitch = max(-89.0, min(89.0, g.pitch - e.rel[1] * deg))
            if e.type == pygame.MOUSEBUTTONDOWN and e.button == 1:
                if g.state == "play":
                    g.shoot(now)
                else:
                    g.reset()
                    g.state = "play"
            if e.type == pygame.KEYDOWN and e.key == pygame.K_r and g.state == "play":
                g.reset()
        if g.state == "play" and now - g.t0 >= s["round_seconds"]:
            g.state = "done"
        if g.state == "play":
            g.draw(scr, now)
        else:
            g.text_screen(scr, menu if g.state == "menu" else g.results())
        pygame.display.flip()
        clock.tick(s["fps_cap"])


if __name__ == "__main__":
    main()
