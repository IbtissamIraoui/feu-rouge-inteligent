"""Génère carrefour.add.xml : décor urbain (trottoirs, passages piétons, immeubles, feux tricolores)."""
import math

P = []
def poly(id, pts, color, layer=1, fill=1):
    s = " ".join("%.2f,%.2f" % p for p in pts)
    P.append('<poly id="%s" type="decor" color="%s" fill="%d" layer="%.1f" shape="%s"/>' % (id, color, fill, layer, s))
def rect(id, x0, y0, x1, y1, color, layer=1):
    poly(id, [(x0, y0), (x1, y0), (x1, y1), (x0, y1)], color, layer)
def disc(id, cx, cy, r, color, layer=3):
    poly(id, [(cx + r * math.cos(a * math.pi / 6), cy + r * math.sin(a * math.pi / 6)) for a in range(12)], color, layer)

W, L = 3.2, 200
# trottoirs le long des 4 bras
for sx in (-1, 1):
    x0, x1 = sorted((sx * W, sx * (W + 2.5)))
    rect("trotN%d" % sx, x0, 8, x1, 200, "#c4c4bc"); rect("trotS%d" % sx, x0, -200, x1, -8, "#c4c4bc")
    y0, y1 = sorted((sx * W, sx * (W + 2.5)))
    rect("trotE%d" % sx, 8, y0, 200, y1, "#c4c4bc"); rect("trotW%d" % sx, -200, y0, -8, y1, "#c4c4bc")
# coins du carrefour (trottoirs d'angle)
for sx in (-1, 1):
    for sy in (-1, 1):
        x0, x1 = sorted((sx * 6.2, sx * 8)); y0, y1 = sorted((sy * 6.2, sy * 8))
        rect("angle%d%d" % (sx, sy), min(x0, x1), min(y0, y1), max(x0, x1), max(y0, y1), "#c4c4bc")
# passages piétons (zèbre) entre ligne d'arrêt et centre
for i in range(-6, 6):
    x = i * 1.0 + 0.1
    rect("zN%d" % i, x, 5.0, x + 0.5, 8.0, "#f5f5f5", 2); rect("zS%d" % i, x, -8.0, x + 0.5, -5.0, "#f5f5f5", 2)
    rect("zE%d" % i, 5.0, x, 8.0, x + 0.5, "#f5f5f5", 2); rect("zW%d" % i, -8.0, x, -5.0, x + 0.5, "#f5f5f5", 2)
# immeubles (blanc cassé / beige, façon El Jadida)
cols = ["#efe6d2", "#e8dcc3", "#f4f1ea", "#d9c9a8"]
k = 0
for sx in (-1, 1):
    for sy in (-1, 1):
        for i, (a, b) in enumerate([(14, 40), (42, 70), (72, 100), (102, 140)]):
            h = 14 + 6 * ((i + k) % 3)
            x0, x1 = sorted((sx * a, sx * b)); y0, y1 = sorted((sy * 14, sy * (14 + h)))
            rect("imm%d" % k, x0, y0, x1, y1, cols[k % 4], 1.5); k += 1
            x0, x1 = sorted((sx * 14, sx * (14 + h))); y0, y1 = sorted((sy * a, sy * b))
            rect("imm%d" % k, x0, y0, x1, y1, cols[(k + 1) % 4], 1.5); k += 1
# feux tricolores : poteau + boîtier + 3 lampes par branche (lampes pilotées par le pont)
heads = {"N": (-4.6, 9.5), "S": (4.6, -9.5), "E": (9.5, 4.6), "W": (-9.5, -4.6)}
for n, (cx, cy) in heads.items():
    rect("boitier_" + n, cx - 0.7, cy - 1.9, cx + 0.7, cy + 1.9, "#1a1a1a", 2.5)
    for j, dy in enumerate((1.2, 0, -1.2)):
        disc("lampe_%s_%d" % (n, j), cx, cy + dy, 0.45, "#3a3a3a")
import os
if os.path.exists("fond.png"):          # photo satellite présente : on ne garde que les feux
    P = [l for l in P if 'id="boitier' in l or 'id="lampe' in l]
open("carrefour.add.xml", "w", encoding="utf-8").write('<additional>\n  ' + "\n  ".join(P) + '\n</additional>\n')
print(len(P), "éléments")
