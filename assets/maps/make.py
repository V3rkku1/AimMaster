"""Layouts of AimMaster's own maps: rooms in, src/ownmaps.h out. Run: python3 assets/maps/make.py [preview.png]  (needs shapely, the preview Pillow)

Same frame as src/valmaps.h: 1024 x 1024, x grows toward the attackers' spawn, y from the A side to the B side, S metres per unit.
Rooms are the floor you can walk on; everything between them becomes walls. Bot spots are picked here: against a wall or cover, spread out, out of sight of the start.
"""
import math, sys, pathlib
from shapely.geometry import Polygon, LineString, Point, box
from shapely.geometry.polygon import orient
from shapely.ops import unary_union
from shapely.prepared import prep

S = 0.16
M = lambda m: m / S  # metres to units


def R(x0, y0, x1, y1, c=0):  # room, corners cut by c
    return box(x0, y0, x1, y1) if not c else Polygon([(x0 + c, y0), (x1 - c, y0), (x1, y0 + c), (x1, y1 - c), (x1 - c, y1), (x0 + c, y1), (x0, y1 - c), (x0, y0 + c)])


def P(*p): return Polygon(list(zip(p[::2], p[1::2])))


class Cover(list):  # (x0, y0, x1, y1, h0, h1, kind)
    def at(s, x, y, w, d, h, k='CRATE', h0=0): s.append((x - M(w) / 2, y - M(d) / 2, x + M(w) / 2, y + M(d) / 2, h0, h0 + h, k))
    def crate(s, x, y, h0=0): s.at(x, y, 2.2, 2.2, 2.1, h0=h0)
    def tall(s, x, y, h0=0): s.at(x, y, 2.4, 2.4, 3.4, h0=h0)
    def small(s, x, y, h0=0): s.at(x, y, 1.5, 1.5, 1.2, h0=h0)
    def barrel(s, x, y, h0=0): s.at(x, y, 1.4, 1.4, 0.94, 'BARREL', h0)
    def cont(s, x, y, up=0, h0=0, h=2.6): s.at(x, y, *((2.5, 6.2) if up else (6.2, 2.5)), h, 'CONT', h0)
    def low(s, x0, y0, x1, y1, h0=0, h=1.2): s.append((x0, y0, x1, y1, h0, h0 + h, 'LOW'))
    def pillar(s, x, y, w=1.6): s.at(x, y, w, w, 9)
    def floor(s, x0, y0, x1, y1, h): s.append((x0, y0, x1, y1, 0, h, 'FLOOR'))
    def rampx(s, x0, y0, x1, y1, h0, h1): s.append((x0, y0, x1, y1, h0, h1, 'RAMPX'))
    def rampy(s, x0, y0, x1, y1, h0, h1): s.append((x0, y0, x1, y1, h0, h1, 'RAMPY'))
    def roof(s, x0, y0, x1, y1, h=6): s.append((x0, y0, x1, y1, h, 11, 'ROOF'))


# name, rooms, cover, sites [(plant zone), (start x, y, yaw), hold area], duel (x, y, x, y), gates (x, y, yaw, x, y, yaw) or None, doors that turn [(x, y)]: shut, the wing lies along x, colours trim / wall / side / floor
MAPS = []


def saltworks():  # coast: a long road, a covered drain and a boiler lane
    c = Cover()
    rooms = [R(850, 430, 985, 610, 14), R(905, 170, 965, 440), P(585, 180, 940, 170, 965, 200, 965, 235, 585, 245), R(300, 110, 600, 330, 18),  # spawn, road, A yard
             R(645, 300, 700, 490), R(585, 285, 700, 325), R(775, 235, 820, 480),  # short, boiler lane
             R(640, 465, 860, 550), R(395, 430, 660, 505), R(240, 440, 410, 495),  # mid
             R(115, 410, 255, 610, 16), R(170, 215, 225, 420), R(170, 180, 320, 240), R(155, 600, 210, 810), R(155, 750, 320, 810),  # defender spawn, ways to A and B
             R(300, 660, 565, 905, 18), R(495, 495, 545, 625), R(430, 610, 545, 670),  # B yard, chute
             R(885, 600, 940, 850), R(735, 795, 940, 850), R(690, 715, 750, 850), R(555, 715, 750, 770)]  # tunnel
    c.floor(300, 110, 392, 172, 3.2), c.rampy(300, 172, 340, 232, 3.2, 0), c.low(350, 168, 392, 172, 3.2, 1.1), c.low(388, 110, 392, 140, 3.2, 1.1)  # loading dock over A
    for x, y in ((430, 230), (452, 230), (520, 145), (560, 300), (330, 310), (610, 232), (830, 190), (680, 340), (470, 300)): c.crate(x, y)
    c.tall(441, 215), c.cont(520, 215), c.barrel(596, 200), c.barrel(541, 145), c.cont(720, 188), c.small(465, 243), c.crate(950, 300), c.barrel(930, 260)
    for x, y in ((700, 482), (640, 445), (420, 490), (330, 450), (560, 442)): c.crate(x, y)
    c.low(520, 492, 565, 505), c.cont(780, 540), c.barrel(715, 482), c.tall(866, 500), c.barrel(790, 330), c.crate(808, 400)
    for x, y in ((345, 705), (480, 845), (540, 690), (330, 880), (445, 700), (640, 726), (740, 838), (900, 740)): c.crate(x, y)
    c.tall(410, 790), c.crate(425, 803), c.cont(480, 760, 1), c.cont(355, 800), c.barrel(496, 845), c.small(396, 803), c.barrel(925, 720), c.crate(170, 640), c.crate(200, 330), c.barrel(500, 560)
    c.roof(690, 715, 940, 850), c.roof(555, 715, 692, 770, 5.5), c.roof(430, 610, 545, 670, 5), c.roof(645, 300, 700, 465, 5.5), c.roof(775, 240, 820, 466, 5)
    MAPS.append(('SALTWORKS', rooms, c, [((400, 190, 500, 280), (930, 210, 0), R(300, 110, 640, 330)), ((370, 740, 470, 840), (715, 745, 0), R(300, 610, 560, 905))], (880, 470, 200, 540), None, [],
                 (44, 112, 190), (255, 252, 244), (214, 226, 236), (226, 220, 206)))


def ironyard():  # works: halls on the A side, a container yard on B, one long middle street with a bridge house
    c = Cover()
    rooms = [R(840, 440, 985, 590), R(790, 330, 870, 460), R(640, 300, 830, 390), R(640, 120, 700, 320), R(560, 120, 700, 180),  # spawn, machine hall, gantry lane
             R(330, 100, 580, 330), R(560, 250, 660, 320), R(240, 220, 350, 290), R(200, 220, 260, 450),  # A hall, side door, defender ways
             R(600, 470, 860, 540), R(520, 420, 620, 580, 14), R(290, 460, 540, 530), R(90, 420, 300, 590, 12),  # middle, bridge house, defender spawn
             R(430, 320, 480, 470), R(540, 570, 590, 690), R(200, 580, 255, 780), R(200, 730, 350, 780),  # connectors
             R(330, 670, 660, 930, 24), R(910, 580, 970, 800), P(660, 760, 970, 740, 970, 800, 940, 830, 640, 830), R(740, 540, 790, 780)]  # container yard, back gate, ditch
    c.floor(330, 100, 400, 230, 3.4), c.rampy(330, 230, 372, 300, 3.4, 0), c.low(396, 100, 400, 190, 3.4, 1.1), c.low(372, 226, 400, 230, 3.4, 1.1)  # crane platform in the A hall
    c.floor(520, 420, 620, 470, 2.4), c.rampx(480, 430, 520, 470, 0, 2.4)
    for x, y in ((470, 170), (485, 170), (550, 300), (430, 310), (560, 140), (680, 190), (655, 370), (850, 345), (600, 262), (300, 232)): c.crate(x, y)
    c.tall(520, 220), c.crate(535, 233), c.cont(445, 260), c.cont(745, 318), c.barrel(690, 380), c.barrel(500, 185), c.small(507, 235), c.cont(740, 372), c.pillar(700, 345), c.pillar(770, 345)
    for x, y in ((820, 530), (680, 480), (330, 470), (400, 520), (235, 440), (455, 380), (575, 640)): c.crate(x, y)
    c.low(560, 540, 605, 552), c.barrel(695, 480), c.cont(710, 532), c.crate(868, 455), c.crate(530, 560)
    c.cont(420, 740), c.cont(420, 740, h0=2.6), c.cont(520, 800, 1), c.cont(600, 720), c.cont(400, 880), c.cont(560, 895), c.cont(480, 700), c.cont(610, 860, 1)
    for x, y in ((455, 800), (455, 860), (350, 820), (640, 790), (800, 822), (940, 680), (765, 620), (215, 640), (500, 905)): c.crate(x, y)
    c.barrel(370, 700), c.barrel(780, 750), c.barrel(960, 760), c.small(440, 815), c.tall(700, 768)
    c.roof(640, 300, 870, 390, 7), c.roof(560, 120, 700, 180, 6), c.roof(520, 420, 620, 580, 8), c.roof(430, 330, 480, 460, 5.5), c.roof(740, 540, 790, 740, 5), c.roof(540, 582, 590, 672, 5)
    MAPS.append(('IRONYARD', rooms, c, [((420, 180, 510, 290), (735, 340, 60), R(330, 100, 580, 330)), ((440, 770, 550, 870), (840, 790, 0), R(330, 670, 620, 930))], (930, 500, 160, 500), None, [],
                 (224, 122, 40), (222, 214, 210), (206, 190, 178), (190, 190, 196)))


def sunkeep():  # desert fort: A up on a terrace with stairs on two sides, B in a court with columns
    c = Cover()
    rooms = [P(860, 400, 960, 400, 990, 440, 990, 580, 960, 620, 860, 620), R(870, 150, 930, 410), P(620, 110, 880, 140, 930, 150, 930, 205, 880, 200, 620, 180), R(330, 90, 640, 330, 30),  # spawn, rampart, A terrace
             R(690, 420, 870, 480), R(690, 270, 750, 480), R(620, 270, 750, 320),  # souk
             R(560, 470, 870, 560), P(470, 440, 580, 440, 620, 480, 620, 560, 580, 590, 470, 590, 430, 560, 430, 480), R(280, 480, 440, 540),  # middle square
             R(140, 400, 300, 620, 20), R(190, 200, 250, 410), R(190, 190, 340, 250), R(500, 320, 550, 450),  # defender spawn, ways
             R(180, 610, 235, 760), R(180, 710, 330, 765), R(310, 650, 600, 920, 40), R(480, 580, 530, 660),  # B court
             R(880, 610, 940, 860), P(700, 800, 940, 800, 940, 860, 700, 870), R(660, 700, 720, 870), R(590, 700, 700, 760), R(760, 550, 810, 810)]  # cistern way
    H = 2.6
    c.floor(330, 90, 520, 260, H), c.rampx(520, 150, 565, 215, H, 0), c.rampy(400, 260, 460, 310, H, 0), c.floor(330, 260, 372, 330, H), c.low(516, 90, 520, 148, H, 1.1), c.low(516, 217, 520, 260, H, 1.1), c.low(462, 256, 516, 260, H, 1.1)
    c.rampx(268, 190, 332, 250, 0, H)
    for x, y in ((430, 130), (443, 130), (500, 105), (350, 240)): c.crate(x, y, H)
    c.tall(430, 200, H), c.small(470, 170, H), c.barrel(490, 245, H), c.crate(350, 110, H)
    for x, y in ((610, 240), (590, 130), (550, 310), (648, 170), (760, 135), (890, 280), (735, 300), (720, 440), (230, 300), (520, 370)): c.crate(x, y)
    c.barrel(625, 190), c.barrel(905, 280), c.cont(800, 185), c.low(690, 370, 722, 378), c.barrel(700, 285), c.crate(840, 432)
    c.pillar(525, 515, 3), c.crate(545, 515), c.crate(600, 545), c.crate(450, 470), c.low(640, 478, 652, 520), c.crate(740, 550), c.barrel(480, 580), c.crate(360, 490), c.tall(850, 500), c.barrel(330, 530)
    for x in (380, 450, 520):
        for y in (720, 860): c.pillar(x, y)
    for x, y in ((450, 780), (465, 780), (560, 690), (340, 700), (350, 880), (560, 880), (690, 745), (715, 855), (925, 730), (785, 640), (208, 690)): c.crate(x, y)
    c.tall(400, 800), c.low(500, 800, 545, 808), c.barrel(480, 795), c.cont(800, 860), c.barrel(590, 780), c.small(415, 812)
    c.roof(690, 270, 750, 420, 6), c.roof(620, 270, 692, 320, 5.5), c.roof(660, 700, 720, 870, 5.5), c.roof(760, 562, 810, 800, 5), c.roof(500, 330, 550, 440, 5.5), c.roof(480, 592, 530, 650, 5), c.roof(310, 650, 600, 740, 7)
    MAPS.append(('SUNKEEP', rooms, c, [((400, 140, 490, 235), (890, 175, 5), R(330, 90, 640, 330)), ((410, 750, 510, 840), (800, 830, 0), R(310, 650, 600, 920))], (930, 440, 220, 560), None, [],
                 (178, 60, 40), (255, 236, 204), (236, 208, 168), (255, 236, 200)))


def relay():  # mountain radio station: two gates join the far ends of the attackers' lanes
    c = Cover()
    rooms = [R(860, 430, 990, 600, 20), R(880, 280, 940, 440), P(700, 200, 900, 200, 940, 240, 940, 290, 700, 290), R(760, 90, 830, 210),  # spawn, A lobby, gate room A
             R(560, 215, 710, 270), R(320, 100, 580, 350, 26),  # A main, A dish
             R(640, 280, 700, 440), R(560, 420, 720, 600, 30), R(430, 480, 570, 545), R(320, 440, 440, 580, 20), R(690, 490, 870, 550),  # mid ring, control room
             R(120, 420, 270, 600, 24), R(260, 480, 330, 540), R(170, 250, 230, 430), R(170, 220, 340, 280), R(170, 590, 230, 780), R(170, 730, 330, 785), R(440, 340, 490, 490),  # defender side
             R(310, 660, 590, 930, 26), R(380, 570, 430, 670), R(570, 760, 720, 815), R(700, 730, 940, 830, 20), R(880, 590, 940, 740), R(640, 590, 690, 770), R(780, 820, 850, 940)]  # B side, gate room B
    c.floor(320, 100, 420, 180, 3.4), c.rampy(320, 180, 366, 244, 3.4, 0), c.low(416, 100, 420, 180, 3.4, 1.1), c.low(368, 176, 416, 180, 3.4, 1.1)
    c.floor(310, 850, 400, 930, 3.4), c.rampy(310, 790, 350, 850, 0, 3.4), c.low(396, 852, 400, 930, 3.4, 1.1), c.low(352, 850, 396, 854, 3.4, 1.1)
    c.floor(320, 440, 440, 480, 1.6), c.rampy(340, 480, 400, 505, 1.6, 0)
    for x, y in ((470, 200), (485, 200), (560, 120), (500, 330), (400, 330), (660, 262), (720, 212), (800, 280), (925, 380), (775, 105), (365, 300)): c.crate(x, y)
    c.tall(455, 255), c.cont(520, 260, 1), c.barrel(575, 225), c.cont(850, 212), c.barrel(735, 212), c.small(470, 262), c.low(560, 280, 575, 330)
    c.pillar(640, 510, 4.5), c.crate(585, 455), c.crate(693, 568), c.low(600, 430, 640, 438), c.crate(780, 500), c.barrel(500, 535), c.crate(420, 560), c.crate(660, 330), c.crate(285, 490), c.crate(465, 400), c.barrel(840, 540)
    for x, y in ((470, 730), (485, 730), (560, 690), (340, 690), (560, 900), (440, 900), (640, 772), (730, 815), (890, 745), (795, 925), (400, 610), (660, 640), (190, 660)): c.crate(x, y)
    c.tall(430, 800), c.cont(520, 820), c.barrel(576, 805), c.small(446, 812), c.cont(800, 745), c.barrel(910, 650), c.crate(200, 330)
    c.roof(560, 215, 700, 270, 5.5), c.roof(640, 290, 700, 440, 5.5), c.roof(570, 760, 700, 815, 5.5), c.roof(640, 590, 690, 760, 5), c.roof(320, 440, 440, 580, 7), c.roof(760, 90, 830, 200, 6), c.roof(780, 830, 850, 940, 6), c.roof(440, 350, 490, 480, 5.5), c.roof(380, 580, 430, 660, 5)
    MAPS.append(('RELAY', rooms, c, [((430, 175, 535, 285), (830, 245, 0), R(320, 100, 580, 350)), ((400, 750, 510, 860), (850, 790, 0), R(310, 660, 590, 930))], (920, 460, 190, 560), (795, 128, -90, 815, 902, 90), [],
                 (40, 196, 214), (214, 224, 236), (232, 238, 246), (196, 206, 218)))


def vane():  # windmill village: two turning doors, one on each way out of the middle
    c = Cover()
    rooms = [R(870, 420, 990, 610, 20), P(780, 220, 920, 220, 950, 250, 950, 440, 890, 440, 890, 280, 780, 280), R(740, 130, 800, 290), R(570, 130, 760, 185),  # spawn, A lane
             R(310, 90, 590, 340, 40), R(620, 250, 750, 300), R(560, 250, 640, 305), R(690, 290, 745, 470),  # A mill, barn
             R(590, 460, 880, 540), R(430, 420, 610, 590, 40), R(250, 470, 440, 535), R(110, 410, 260, 600, 24),  # middle green, defender spawn
             R(480, 330, 535, 430), R(480, 580, 535, 700), R(160, 220, 215, 420), R(160, 200, 330, 260), R(160, 590, 215, 800), R(160, 745, 330, 800),  # doors' ways, defender ways
             R(310, 680, 600, 930, 40), R(590, 740, 720, 795), R(700, 640, 760, 800), R(700, 640, 940, 700), R(890, 600, 950, 700), R(740, 530, 790, 650), R(590, 860, 800, 910), R(750, 690, 800, 910)]  # B farm, two ways in
    for y in (380, 640):
        for x in (485.5, 528.5): c.at(x, y, 1.76, 0.6, 11)  # jambs of the turning doors
    c.floor(310, 90, 400, 190, 3.2), c.rampx(400, 90, 440, 130, 3.2, 0), c.low(396, 132, 400, 190, 3.2, 1.1), c.low(330, 186, 396, 190, 3.2, 1.1)
    c.at(480, 215, 7, 7, 9)  # the mill
    for x, y in ((430, 260), (555, 150), (540, 320), (360, 320), (440, 310), (600, 172), (780, 150), (800, 270), (940, 330), (640, 262), (705, 330)): c.crate(x, y)
    c.barrel(415, 260), c.cont(520, 280), c.barrel(752, 270), c.barrel(620, 172), c.low(360, 240, 395, 247), c.small(560, 262)
    c.pillar(520, 505, 3.4), c.crate(538, 520), c.crate(450, 450), c.low(575, 440, 590, 452), c.crate(650, 530), c.crate(780, 470), c.barrel(665, 530), c.crate(330, 482), c.low(560, 560, 590, 568), c.barrel(460, 575), c.tall(880, 510)
    c.at(420, 800, 5, 5, 9)  # the silo
    for x, y in ((480, 750), (495, 750), (350, 720), (560, 710), (500, 850), (360, 890), (560, 900), (680, 750), (740, 680), (870, 652), (775, 895), (640, 872), (765, 600), (188, 690)): c.crate(x, y)
    c.cont(450, 890), c.barrel(516, 850), c.barrel(590, 770), c.small(482, 765), c.barrel(930, 640), c.crate(190, 330)
    c.roof(570, 130, 740, 185, 6), c.roof(560, 250, 750, 300, 5.5), c.roof(690, 300, 745, 460, 5.5), c.roof(480, 340, 535, 420, 5), c.roof(480, 590, 535, 690, 5), c.roof(590, 740, 700, 795, 5.5), c.roof(590, 860, 750, 910, 5.5), c.roof(740, 540, 790, 640, 5)
    MAPS.append(('VANE', rooms, c, [((380, 200, 440, 300), (850, 250, 0), R(310, 90, 590, 340)), ((450, 760, 560, 840), (850, 675, 0), R(310, 680, 600, 930))], (930, 450, 170, 560), None, [(507, 380), (507, 640)],
                 (196, 154, 40), (250, 242, 224), (214, 196, 170), (206, 214, 186)))


def terrace():  # canal town on a slope: the ground rises in steps from the attackers to the defenders
    c = Cover()
    rooms = [R(850, 410, 985, 610, 10), R(880, 200, 940, 420), R(690, 170, 940, 230), R(690, 170, 750, 330), R(560, 270, 750, 330), R(320, 120, 580, 370, 20),  # spawn, A canal, A garden
             R(700, 440, 860, 500), R(560, 400, 720, 600, 12), R(420, 380, 480, 480), R(420, 450, 570, 560), R(260, 470, 430, 540),  # market
             R(120, 410, 270, 610, 14), R(160, 240, 220, 420), R(160, 200, 330, 260), R(160, 600, 220, 800), R(160, 740, 330, 800), R(420, 360, 480, 400),  # defender side
             R(310, 690, 580, 930, 20), R(600, 590, 655, 760), R(570, 740, 655, 795), R(560, 850, 800, 905), R(740, 760, 800, 905), R(740, 760, 940, 815), R(885, 600, 940, 815)]  # B wharf
    c.floor(120, 410, 270, 610, 3), c.floor(160, 200, 270, 420, 3), c.floor(160, 600, 220, 800, 3)
    c.rampx(270, 470, 330, 540, 3, 1.5), c.floor(330, 470, 430, 540, 1.5), c.floor(420, 380, 480, 480, 1.5), c.floor(420, 450, 520, 560, 1.5), c.rampx(520, 450, 556, 560, 1.5, 0)  # square above the market
    c.rampx(270, 200, 330, 260, 3, 1.5), c.floor(320, 120, 450, 370, 1.5), c.rampx(450, 200, 480, 280, 1.5, 0), c.low(448, 120, 452, 198, 1.5, 1.0), c.low(448, 284, 452, 340, 1.5, 1.0), c.floor(420, 358, 480, 385, 1.5)
    c.rampx(220, 740, 280, 800, 3, 1.2), c.floor(280, 740, 330, 800, 1.2), c.rampx(330, 740, 352, 800, 1.2, 0)
    for x, y in ((370, 150), (390, 330), (425, 240)): c.crate(x, y, 1.5)
    c.small(410, 240, 1.5), c.tall(345, 290, 1.5), c.barrel(470, 135)
    for x, y in ((500, 160), (560, 220), (520, 300), (620, 315), (705, 190), (820, 215), (930, 300), (560, 355), (505, 240)): c.crate(x, y)
    c.barrel(735, 250), c.cont(640, 285), c.barrel(910, 250), c.low(490, 330, 530, 338)
    c.cont(640, 470), c.cont(640, 540, h=2.2), c.crate(580, 415), c.crate(700, 585), c.crate(780, 455), c.barrel(600, 585), c.low(660, 420, 700, 427), c.barrel(840, 490), c.crate(865, 440)
    c.crate(470, 545, 1.5), c.crate(435, 400, 1.5), c.crate(370, 485, 1.5), c.small(150, 540, 3), c.crate(190, 330, 3), c.crate(190, 690, 3)
    for x, y in ((420, 770), (435, 770), (540, 710), (360, 710), (340, 900), (470, 900), (540, 890), (640, 640), (590, 780), (700, 862), (785, 775), (900, 690), (410, 860)): c.crate(x, y)
    c.tall(500, 820), c.crate(515, 833), c.cont(400, 830), c.barrel(620, 862), c.small(486, 833), c.barrel(925, 740)
    c.roof(690, 180, 750, 270, 6), c.roof(560, 270, 690, 330, 5.5), c.roof(600, 600, 655, 740, 5), c.roof(560, 850, 740, 905, 5.5), c.roof(420, 385, 480, 450, 7), c.roof(700, 440, 850, 500, 6)
    MAPS.append(('TERRACE', rooms, c, [((345, 180, 440, 280), (900, 210, 0), R(320, 120, 560, 370)), ((430, 745, 530, 805), (850, 785, 0), R(310, 690, 580, 930))], (920, 450, 200, 440), None, [],
                 (190, 64, 128), (240, 222, 214), (222, 206, 196), (214, 214, 220)))


def rails(c):  # stepped balustrades on the open sides of every ramp: nobody gets on or off halfway
    fl, out = [box(*k[:4]) for k in c if k[6] == 'FLOOR'], []
    for x0, y0, x1, y1, h0, h1, k in [k for k in c if k[6][:4] == 'RAMP']:
        ax = k == 'RAMPX'
        for side in (0, 1):
            for i in range(4):
                a, b = i / 4, (i + 1) / 4
                h = max(h0 + (h1 - h0) * a, h0 + (h1 - h0) * b)
                e = (y1 if side else y0) if ax else (x1 if side else x0)
                u, v = ((x0 + (x1 - x0) * t if ax else y0 + (y1 - y0) * t) for t in (a, b))
                o = e + (6 if side else -6)
                q = Point((u + v) / 2, o) if ax else Point(o, (u + v) / 2)
                if not WALK.contains(q) or any(f.contains(q) for f in fl): continue
                lo, hi = (e - 3, e) if side else (e, e + 3)
                out.append((u, lo, v, hi, 0, h + 0.8, 'LOW') if ax else (lo, u, hi, v, 0, h + 0.8, 'LOW'))
    c.extend(out)


SOLID = ('CRATE', 'CONT', 'BARREL', 'LOW')


def spots(area, blocks, start, n, have=()):  # farthest-point picks among places against something solid that the start can't see
    solid = unary_union(blocks) if blocks else Polygon()
    free = area.buffer(-M(0.75)).difference(solid.buffer(M(0.75)))
    near = free.difference(area.buffer(-M(2.2)).difference(solid.buffer(M(1.6))))
    x0, y0, x1, y1 = area.bounds
    pf, wall = prep(near), WALK
    pts = [(x, y) for x in range(int(x0), int(x1) + 1, 6) for y in range(int(y0), int(y1) + 1, 6) if pf.contains(Point(x, y)) and not (start and wall.contains(LineString([(x, y), start])))]
    out = list(have)
    while len(out) - len(have) < n and pts:
        q = max(pts, key=lambda p: (min((math.dist(p, o) for o in out), default=-math.dist(p, area.centroid.coords[0])), p))
        out.append(q), pts.remove(q)
    return out[len(have):]


def clean(pt): return ', '.join(f'{round(v)}' for p in pt for v in p)


def num(v): return f'{round(v, 2):g}' + ('f' if round(v, 2) % 1 else '')


def main():
    global WALK
    for f in (saltworks, ironyard, sunkeep, relay, vane, terrace): f()
    o = ['// Written by assets/maps/make.py: the rooms and cover are designed there. Do not edit here.']
    pages = []
    for name, rooms, c, sites, duel, gates, doors, col in ((*m[:7], m[7:]) for m in MAPS):
        area = unary_union([r.buffer(0.01, join_style=2) for r in rooms]).simplify(0.5)
        assert area.geom_type == 'Polygon', (name, 'rooms do not touch')
        assert Polygon(area.exterior).buffer(-2).geom_type == 'Polygon'
        WALK = prep(area)
        rails(c)
        for k in c:
            if k[6] in SOLID and min(k[2] - k[0], k[3] - k[1]) > 6 and not WALK.contains(box(*k[:4]).buffer(-3)): print(name, 'cover in a wall', [round(v) for v in k[:4]])
        g = orient(area, 1.0)
        rings = [list(g.exterior.coords)[:-1]] + [list(r.coords)[:-1] for r in g.interiors if Polygon(r).area > 60]
        o.append(f'static const short {name}_WALL[] = {{' + ' '.join(f'\n    {clean(r)}, -1,' for r in rings) + '\n    -2};')
        o.append(f'static const Mb {name}_MB[] = {{')
        for k in range(0, len(c), 8): o.append('    ' + ', '.join(f'{{{", ".join(str(round(v)) for v in b[:4])}, {num(b[4])}, {num(b[5])}, MB_{b[6]}}}' for b in c[k:k + 8]) + ',')
        for x, y in doors: o.append(f'    {{{round(x - M(2.6))}, {round(y - 1)}, {round(x + M(2.6))}, {round(y + 1)}, 0, 4.6f, MB_DOOR}}, {{{round(x - M(2.6))}, {round(y - 3)}, {round(x + M(2.6))}, {round(y + 3)}, 4.6f, 11, MB_ROOF}},')
        o.append('};')
        blocks = [box(*b[:4]) for b in c if b[6] in SOLID] + [Point(x, y).buffer(M(2.8)) for x, y in doors]
        blocks += [Point(gates[i], gates[i + 1]).buffer(M(2)) for i in (0, 3)] if gates else []
        sp, st = [], []
        for z, (sx, sy, yaw), hold in sites:
            q = spots(area.intersection(hold), blocks, (sx, sy), 11, sp)
            st.append(f'{{{", ".join(map(str, z))}, {sx}, {sy}, {yaw}, {len(sp)}, {len(q)}}}'), sp.extend(q)
            if len(q) < 11: print(name, 'only', len(q), 'spots')
            if not WALK.contains(Point(sx, sy)) or any(b.buffer(M(0.6)).contains(Point(sx, sy)) for b in blocks): print(name, 'start in something', sx, sy)
        sp += spots(area, blocks, None, 22, sp)
        o.append(f'static const short {name}_SP[][2] = {{{", ".join(f"{{{x}, {y}}}" for x, y in sp)}}};')
        gt = '{' + ', '.join(map(str, gates)) + '}' if gates else '{0}'
        o.append(f'static const VMap VM_{name} = {{{S}f, {name}_WALL, {name}_MB, NA_({name}_MB), {name}_SP, NA_({name}_SP), {{{", ".join(st)}}}, {len(st)}, {{{", ".join(map(str, duel))}}}, ' + ', '.join(f'{{{", ".join(map(str, k))}, 255}}' for k in col) + f', {gt}}};')
        pages.append((name, area, c, sites, duel, gates, doors, sp))
    pathlib.Path(__file__).parents[2].joinpath('src/ownmaps.h').write_text('\n'.join(o) + '\n')
    if len(sys.argv) > 1: preview(pages, sys.argv[1])


def preview(pages, path):
    from PIL import Image, ImageDraw
    W = 1000
    im = Image.new('RGB', (W * 3, W * 2), (60, 60, 66))
    for i, (name, area, c, sites, duel, gates, doors, sp) in enumerate(pages):
        p = Image.new('RGB', (1024, 1024), (60, 60, 66)); d = ImageDraw.Draw(p)
        d.polygon(area.exterior.coords, fill=(205, 200, 190))
        for r in area.interiors: d.polygon(r.coords, fill=(60, 60, 66))
        for k in c:
            f = {'FLOOR': (170, 185, 215), 'RAMPX': (190, 205, 170), 'RAMPY': (190, 205, 170), 'CRATE': (150, 105, 60), 'CONT': (60, 100, 170), 'BARREL': (170, 60, 50), 'LOW': (110, 110, 110)}.get(k[6])
            if f and k[2] > k[0] and k[3] > k[1]: d.rectangle(k[:4], fill=f)
            elif k[6] == 'ROOF': d.rectangle(k[:4], outline=(230, 120, 220))
        for z, st, h in sites: d.rectangle(z, outline=(255, 60, 40), width=3), d.ellipse((st[0] - 7, st[1] - 7, st[0] + 7, st[1] + 7), fill=(40, 180, 40))
        for j, (x, y) in enumerate(sp): d.ellipse((x - 4, y - 4, x + 4, y + 4), fill=(255, 0, 200) if j < 22 else (0, 0, 0))
        for k in (0, 2): d.ellipse((duel[k] - 6, duel[k + 1] - 6, duel[k] + 6, duel[k + 1] + 6), outline=(0, 90, 255), width=3)
        for x, y in doors: d.line((x - 16, y, x + 16, y), fill=(255, 140, 0), width=5)
        if gates: d.ellipse((gates[0] - 9, gates[1] - 9, gates[0] + 9, gates[1] + 9), fill=(0, 220, 230)), d.ellipse((gates[3] - 9, gates[4] - 9, gates[3] + 9, gates[4] + 9), fill=(0, 220, 230))
        d.text((20, 20), name, fill=(255, 255, 255))
        im.paste(p.resize((W, W)), (i % 3 * W, i // 3 * W))
    im.save(path)


main()
