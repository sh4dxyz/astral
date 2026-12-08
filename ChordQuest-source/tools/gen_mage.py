#!/usr/bin/env python3
"""Generates the mage portrait sprite (24x26) used by QuestUI::drawBard.
Usage: gen_mage.py [out.png]   -> prints the C++ rows, optionally renders a zoomed PNG preview."""
import math, sys, zlib, struct

W, H = 24, 26
g = [['.'] * W for _ in range(H)]
BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]

def put(x, y, c):
    if 0 <= x < W and 0 <= y < H: g[y][x] = c

def dith(x, y, level):  # True where the darker colour goes
    return BAYER[y & 3][x & 3] < level

def ell(cx, cy, rx, ry):
    return {(x, y) for y in range(H) for x in range(W) if ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 <= 1.0}

# ---------------------------------------------------------------- robe (back)
ROBE_TOP = 16
robe = set()
for y in range(ROBE_TOP, 25):
    if y == ROBE_TOP: l, r = 6, 15
    elif y == ROBE_TOP + 1: l, r = 4, 17
    else:
        l = 3 - (y - 18) // 4
        r = 18 + (y - 18) // 4
    for x in range(l, r + 1): robe.add((x, y))
for (x, y) in robe:
    c = 'r'
    if x >= 14 and dith(x, y, 6): c = 'e'
    if x >= 16: c = 'e'
    if x <= 6 and dith(x, y, 5): c = 'R'
    if y >= 20 and (x + y // 3) % 5 == 0: c = 'e'                 # folds
    if y >= 22 and dith(x, y, 8): c = 'e'
    put(x, y, c)
for x in range(0, W):                                             # gold hem
    if (x, 24) in robe: put(x, 24, 'g' if x % 2 == 0 else 'G')
for y in range(ROBE_TOP + 4, 24): put(11, y, 'G' if y % 2 else 'g')   # front trim (hidden by beard higher up)
for x in range(7, 16): put(x, 20, 'G')                                  # belt
put(10, 20, 'g'); put(11, 20, 'g'); put(10, 21, 'o')                    # buckle
# collar
for x in range(7, 15): put(x, ROBE_TOP, 'R')

# ---------------------------------------------------------------- beard + moustache
beard = {16: (8, 13), 17: (7, 14), 18: (7, 14), 19: (8, 13), 20: (8, 13), 21: (9, 12), 22: (9, 11), 23: (10, 10)}
for y, (l, r) in beard.items():
    for x in range(l, r + 1):
        c = 'w'
        if x >= r - 1: c = 'v'
        if y >= 20 and dith(x, y, 6): c = 'v'
        if (x * 2 + y) % 7 == 0 and 17 < y < 22: c = 'v'          # strands
        put(x, y, c)
put(10, 16, 's'); put(11, 16, 'S')                                 # nose tip: the only visible face part
put(8, 16, 'v'); put(13, 16, 'v')

# ---------------------------------------------------------------- hat brim (seen from above)
CX, CY, RX, RY = 10.2, 12.1, 9.3, 3.5
brim = ell(CX, CY, RX, RY)
for (x, y) in brim:
    u = (x - CX) / RX
    v = (y - CY) / RY
    c = 'b'
    if v < -0.35 and u < 0.2: c = 'B'
    elif v > 0.2: c = 'd' if dith(x, y, 10) else 'b'
    if v > 0.62: c = 'D' if dith(x, y, 12) else 'd'
    if abs(u) > 0.78 and v > -0.2: c = 'd'
    put(x, y, c)
# lit rim along the upper-left edge
for (x, y) in brim:
    if (x - 1, y) not in brim or (x, y - 1) not in brim:
        if x < 11 and y < 13: put(x, y, 'B')

# ---------------------------------------------------------------- cone (bent, drooping tip)
cone = set()
for y in range(0, 10):
    t = y / 9.0
    centre = 10.2 - 5.4 * (1 - t) ** 1.7
    width = 1.8 + 8.6 * t ** 0.95
    for x in range(int(round(centre - width / 2)), int(round(centre + width / 2)) + 1): cone.add((x, y))
cone |= ell(10.2, 9.3, 5.4, 1.9)
bounds = {}
for (x, y) in cone:
    lo, hi = bounds.get(y, (99, -1))
    bounds[y] = (min(lo, x), max(hi, x))
for (x, y) in cone:
    lo, hi = bounds[y]
    u = (x - lo) / max(1, hi - lo)
    c = 'b'
    if u < 0.28 or (u < 0.42 and dith(x, y, 8)): c = 'B'
    if u > 0.74 or (u > 0.58 and dith(x, y, 7)): c = 'd'
    put(x, y, c)
# slumped tip hooks down
for (x, y, c) in [(3, 1, 'b'), (3, 2, 'd')]:
    put(x, y, c)
# gold band around the base + buckle
for (x, y) in cone:
    if y == 8: put(x, y, 'g')
    if y == 9: put(x, y, 'G')
    if y == 10: put(x, y, 'd')
put(10, 8, 'y'); put(11, 8, 'y'); put(10, 9, 'o'); put(11, 9, 'o')
# yellow star on the cone
star = ["..y..", ".yyy.", "yyyyy", ".yyy.", ".y.y."]
for sy, row in enumerate(star):
    for sx, ch in enumerate(row):
        if ch == 'y': put(6 + sx, 2 + sy, 'y' if sx + sy < 5 else 'o')
put(8, 3, 'C')

# ---------------------------------------------------------------- staff, sleeve, hand, gem
for y in range(5, 25):
    put(20, y, 'T'); put(21, y, 't')
for x in range(19, 23): put(x, 4, 't')
for (x, y, c) in [(20, 0, 'C'), (21, 0, 'c'),
                  (19, 1, 'c'), (20, 1, 'C'), (21, 1, 'c'), (22, 1, 'm'),
                  (19, 2, 'c'), (20, 2, 'c'), (21, 2, 'c'), (22, 2, 'm'),
                  (20, 3, 'm'), (21, 3, 'm')]:
    put(x, y, c)
for (x, y) in [(15, 17), (16, 17), (16, 18), (17, 18), (17, 19), (18, 19), (18, 20), (19, 20)]:
    put(x, y, 'e' if x >= 17 else 'r'); put(x + 1, y, 'e' if x + 1 >= 17 else 'r')
for (x, y) in [(19, 18), (20, 18), (21, 18), (19, 19), (20, 19), (21, 19)]:
    put(x, y, 's' if y == 18 else 'S')
put(19, 20, 'e'); put(20, 20, 'e')
# tiny embroidered stars on the robe
for (x, y) in [(5, 19), (6, 22), (15, 22), (14, 19)]:
    if g[y][x] in 'reR': put(x, y, 'y')
put(5, 22, 'o')

# ---------------------------------------------------------------- outline pass (outer silhouette, ink)
filled = [[g[y][x] != '.' for x in range(W)] for y in range(H)]
for y in range(H):
    for x in range(W):
        if filled[y][x]: continue
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nx, ny = x + dx, y + dy
            if 0 <= nx < W and 0 <= ny < H and filled[ny][nx]:
                g[y][x] = 'k'; break
# separation lines (brim / cone / robe / beard)
for y in range(H):
    for x in range(W):
        a = g[y][x]
        if a == '.' or a == 'k': continue
# dark line where the brim front meets the beard
for x in range(6, 15):
    if g[15][x] == 'D' and g[16][x] in 'wvsS': g[15][x] = 'k'

rows = [''.join(r) for r in g]
for r in rows: assert len(r) == W
print('\n'.join(rows))
print()
print('static const char* mage[] = {')
for r in rows: print(f'    "{r}",')
print('};')

if len(sys.argv) > 1:
    pal = {'.': (0x0F, 0x11, 0x16), 'k': (0x14, 0x14, 0x1E), 'b': (0x2E, 0x5B, 0xC8), 'B': (0x6F, 0xA0, 0xF0), 'd': (0x1F, 0x3C, 0x8C),
           'D': (0x16, 0x2A, 0x64), 'y': (0xF8, 0xD8, 0x60), 'o': (0xE8, 0x9A, 0x3C), 'g': (0xE0, 0xB0, 0x40), 'G': (0x9A, 0x6A, 0x20),
           'w': (0xF0, 0xF0, 0xF4), 'v': (0xB4, 0xB8, 0xCC), 's': (0xF4, 0xC8, 0xA0), 'S': (0xC8, 0x90, 0x70),
           'r': (0x4A, 0x3F, 0xA8), 'R': (0x70, 0x68, 0xD8), 'e': (0x2E, 0x28, 0x70), 't': (0x8C, 0x5A, 0x34), 'T': (0xC0, 0x8A, 0x52),
           'c': (0x70, 0xD8, 0xF8), 'C': (0xFF, 0xF2, 0xA8), 'm': (0x3A, 0x8C, 0xC0)}
    Z = 14
    out = bytearray()
    for y in range(H * Z):
        out.append(0)
        for x in range(W * Z): out += bytes(pal[g[y // Z][x // Z]])
    def ch(t, b): return struct.pack('>I', len(b)) + t + b + struct.pack('>I', zlib.crc32(t + b) & 0xffffffff)
    open(sys.argv[1], 'wb').write(b'\x89PNG\r\n\x1a\n' + ch(b'IHDR', struct.pack('>IIBBBBB', W * Z, H * Z, 8, 2, 0, 0, 0)) + ch(b'IDAT', zlib.compress(bytes(out), 6)) + ch(b'IEND', b''))
