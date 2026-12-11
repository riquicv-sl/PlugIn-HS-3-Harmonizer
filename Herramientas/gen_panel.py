import math, random, subprocess, sys

# ---- Generador del panel HS-3 (reconstruido del original) ----
# Uso: python3 gen_fondo.py <salida_fondo_2x.png> <salida_selector_2x.png> <modo>
#   modo "original": escala del selector de 4 posiciones (para verificar fidelidad)
#   modo "10":       escala de 10 posiciones

W, H = 1200, 600
CREAM = "#E8E0C8"
FONT = "Oswald, 'Bebas Neue', 'Roboto Condensed', 'Arial Narrow', sans-serif"
random.seed(7)

def pol(cx, cy, r, deg):
    a = math.radians(deg)
    return cx + r * math.sin(a), cy - r * math.cos(a)

def txt(x, y, s, size, ls=1, anchor="middle", fill=CREAM, op=0.85, weight=500, extra=""):
    return (f'<text x="{x:.1f}" y="{y:.1f}" font-family="{FONT}" font-size="{size}" '
            f'font-weight="{weight}" letter-spacing="{ls}" text-anchor="{anchor}" '
            f'fill="{fill}" fill-opacity="{op}" {extra}>{s}</text>')

defs = f'''
<defs>
  <filter id="grain" x="0" y="0" width="100%" height="100%">
    <feTurbulence type="fractalNoise" baseFrequency="0.85" numOctaves="3" seed="4" result="n"/>
    <feColorMatrix in="n" type="matrix" values="0 0 0 0 0  0 0 0 0 0  0 0 0 0 0  0.9 0 0 0 -0.32"/>
  </filter>
  <filter id="mottle" x="0" y="0" width="100%" height="100%">
    <feTurbulence type="fractalNoise" baseFrequency="0.012 0.02" numOctaves="3" seed="11" result="n"/>
    <feColorMatrix in="n" type="matrix" values="0 0 0 0 0.20  0 0 0 0 0.24  0 0 0 0 0.25  0 0 0 0.9 -0.30"/>
  </filter>
  <filter id="chip" x="-30%" y="-30%" width="160%" height="160%">
    <feTurbulence type="fractalNoise" baseFrequency="0.09" numOctaves="2" seed="5" result="t"/>
    <feDisplacementMap in="SourceGraphic" in2="t" scale="14" xChannelSelector="R" yChannelSelector="G"/>
  </filter>
  <filter id="rub" x="-30%" y="-30%" width="160%" height="160%">
    <feTurbulence type="fractalNoise" baseFrequency="0.25" numOctaves="2" seed="9" result="t"/>
    <feDisplacementMap in="SourceGraphic" in2="t" scale="6" xChannelSelector="R" yChannelSelector="G" result="d"/>
    <feGaussianBlur in="d" stdDeviation="1.6"/>
  </filter>
  <filter id="sh" x="-40%" y="-40%" width="180%" height="180%">
    <feGaussianBlur in="SourceAlpha" stdDeviation="4"/>
    <feOffset dx="4" dy="4" result="b"/>
    <feComponentTransfer><feFuncA type="linear" slope="0.45"/></feComponentTransfer>
    <feMerge><feMergeNode/><feMergeNode in="SourceGraphic"/></feMerge>
  </filter>
  <filter id="glow" x="-100%" y="-100%" width="300%" height="300%">
    <feGaussianBlur stdDeviation="7"/>
  </filter>
  <filter id="soft"><feGaussianBlur stdDeviation="1.5"/></filter>
  <mask id="worn" maskUnits="userSpaceOnUse" x="0" y="0" width="{W}" height="{H}">
    <rect width="{W}" height="{H}" fill="white"/>
    <rect width="{W}" height="{H}" filter="url(#wornspecks)"/>
  </mask>
  <filter id="wornspecks" x="0" y="0" width="100%" height="100%">
    <feTurbulence type="fractalNoise" baseFrequency="0.55" numOctaves="2" seed="21" result="n"/>
    <feColorMatrix in="n" type="matrix" values="0 0 0 0 0  0 0 0 0 0  0 0 0 0 0  3.2 0 0 0 -1.9"/>
  </filter>
  <radialGradient id="bakelite" cx="0.35" cy="0.3" r="0.8">
    <stop offset="0" stop-color="#3A3632"/><stop offset="0.45" stop-color="#1d1a17"/><stop offset="1" stop-color="#141210"/>
  </radialGradient>
  <radialGradient id="alu" cx="0.4" cy="0.35" r="0.75">
    <stop offset="0" stop-color="#d4d6d2"/><stop offset="0.6" stop-color="#A7A9A6"/><stop offset="1" stop-color="#7c7e7b"/>
  </radialGradient>
  <linearGradient id="chrome" x1="0" y1="0" x2="1" y2="0">
    <stop offset="0" stop-color="#6d706f"/><stop offset="0.35" stop-color="#f2f3f1"/>
    <stop offset="0.6" stop-color="#a9aca9"/><stop offset="1" stop-color="#5d605f"/>
  </linearGradient>
  <radialGradient id="chromeR" cx="0.35" cy="0.3" r="0.8">
    <stop offset="0" stop-color="#f4f5f3"/><stop offset="0.5" stop-color="#a6a9a6"/><stop offset="1" stop-color="#5a5d5c"/>
  </radialGradient>
  <linearGradient id="brass" x1="0" y1="0" x2="0" y2="1">
    <stop offset="0" stop-color="#b59c68"/><stop offset="0.5" stop-color="#9C8456"/><stop offset="1" stop-color="#7d6740"/>
  </linearGradient>
  <radialGradient id="screw" cx="0.35" cy="0.3" r="0.8">
    <stop offset="0" stop-color="#d9d9d4"/><stop offset="0.6" stop-color="#9a9a94"/><stop offset="1" stop-color="#5f5f5a"/>
  </radialGradient>
  <radialGradient id="amber" cx="0.4" cy="0.38" r="0.7">
    <stop offset="0" stop-color="#FFE2A8"/><stop offset="0.45" stop-color="#FF9A1F"/><stop offset="1" stop-color="#A85600"/>
  </radialGradient>
  <radialGradient id="ledoff" cx="0.4" cy="0.38" r="0.7">
    <stop offset="0" stop-color="#7a2a20"/><stop offset="0.5" stop-color="#4A1410"/><stop offset="1" stop-color="#260806"/>
  </radialGradient>
  <radialGradient id="vuface" cx="0.5" cy="0.62" r="0.65">
    <stop offset="0" stop-color="#FBEFC4"/><stop offset="0.7" stop-color="#EFE3B8"/><stop offset="1" stop-color="#d9c995"/>
  </radialGradient>
  <radialGradient id="vulight" cx="0.5" cy="0.7" r="0.55">
    <stop offset="0" stop-color="#FFD58A" stop-opacity="0.30"/><stop offset="1" stop-color="#FFD58A" stop-opacity="0"/>
  </radialGradient>
  <clipPath id="vuclip"><rect x="926" y="102" width="188" height="118" rx="3"/></clipPath>
</defs>'''

MODO = sys.argv[3]
if MODO == "original":
    POSICIONES = list(zip((-90, -30, 30, 90), ("−12", "−7", "+7", "+12")))
else:
    etiquetas = ("−12", "−7", "−5", "−4", "−3", "+3", "+4", "+5", "+7", "+12")
    angulos = [-120 + 240 * i / 9 for i in range(10)]
    POSICIONES = list(zip(angulos, etiquetas))

K = 0.8
random.seed(7)
COLS = {"ORIGINAL": 195, "VOZ A": 475, "VOZ B": 755}
SEL_Y, LVL_Y, TOG_Y = 172, 315, 560
CH_Y = 440                      # fila de perillas pequeñas
LX, LY = 1020, 440
PX, PY, R = 1020, 248, 92
ang = lambda p: -44 + 88 * (p - 10) / (141.3 - 10)

bg = []
A = bg.append
A(f'<rect width="{W}" height="{H}" fill="#6E8A8F"/>')
A(f'<rect width="{W}" height="{H}" filter="url(#mottle)"/>')
A(f'<rect width="{W}" height="{H}" filter="url(#grain)" opacity="0.55"/>')
for x0 in (0, 1160):
    A(f'<rect x="{x0}" y="0" width="40" height="{H}" fill="#637C81" opacity="0.92"/>')
A(f'<rect x="40" y="0" width="2" height="{H}" fill="#000" opacity="0.18"/>')
A(f'<rect x="1158" y="0" width="2" height="{H}" fill="#000" opacity="0.18"/>')

def chip(cx, cy, r, n=11):
    pts = []
    for i in range(n):
        a = 2 * math.pi * i / n
        rr = r * random.uniform(0.55, 1.15)
        pts.append(f"{cx + rr * math.cos(a):.1f},{cy + rr * math.sin(a) * random.uniform(0.6, 1.1):.1f}")
    pl = " ".join(pts)
    return (f'<g filter="url(#chip)"><polygon points="{pl}" fill="#8A7F6E"/>'
            f'<polygon points="{pl}" fill="#B8B4A8" transform="translate({cx} {cy}) scale(0.6) translate({-cx} {-cy})"/></g>')
for s in [(8, 6, 16), (30, 590, 18), (1192, 8, 15), (1172, 592, 17), (52, 14, 10), (1140, 8, 9), (200, 596, 9),
          (640, 594, 11), (1000, 596, 8), (6, 240, 8), (1194, 300, 9), (420, 4, 7), (860, 5, 8), (300, 6, 6),
          (760, 597, 6), (20, 18, 12), (1180, 580, 12), (110, 598, 7), (1100, 3, 7), (560, 598, 7), (3, 470, 7), (1197, 150, 7),
          (5, 360, 6), (1196, 420, 7)]:
    A(chip(*s))
for _ in range(26):
    x = random.uniform(60, 1130); y = random.uniform(85, 590)
    L = random.uniform(10, 45); a = random.uniform(-6, 6)
    A(f'<line x1="{x:.1f}" y1="{y:.1f}" x2="{x + L*math.cos(math.radians(a)):.1f}" y2="{y + L*math.sin(math.radians(a)):.1f}" '
      f'stroke="#B8B4A8" stroke-width="0.7" opacity="{random.uniform(0.18, 0.35):.2f}"/>')

def screw(cx, cy):
    s = (f'<circle cx="{cx}" cy="{cy}" r="14" fill="#7A4E2D" opacity="0.4" filter="url(#soft)"/>'
         f'<rect x="{cx-7}" y="{cy-13}" width="14" height="26" rx="7" fill="#1e2526"/>'
         f'<g filter="url(#sh)"><circle cx="{cx}" cy="{cy}" r="9" fill="url(#screw)"/></g>')
    a = random.uniform(0, 180)
    x1, y1 = pol(cx, cy, 7, a); x2, y2 = pol(cx, cy, -7, a)
    return s + (f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" stroke="#3b3b37" stroke-width="2"/>'
                f'<circle cx="{cx+3}" cy="{cy+3}" r="3" fill="#7A4E2D" opacity="0.55" filter="url(#soft)"/>')
for cx in (20, 1180):
    for cy in (60, 540):
        A(screw(cx, cy))

def rub(cx, cy, r):
    return f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="none" stroke="#9fb3b4" stroke-width="9" opacity="0.32" filter="url(#rub)"/>'
for cx in list(COLS.values()) + [1020]:
    A(rub(cx, LVL_Y, 60))
for cx in (475, 755):
    A(rub(cx, SEL_Y, 44))
CHICAS = [(195, "PANEO"), (413, "AFINACIÓN"), (537, "PANEO"), (693, "AFINACIÓN"), (817, "PANEO")]
for cx, _ in CHICAS:
    A(rub(cx, CH_Y, 34))

silk = []; Sk = silk.append
Sk(f'<line x1="40" y1="76" x2="1160" y2="76" stroke="{CREAM}" stroke-opacity="0.85" stroke-width="1"/>')
for x in (335, 615, 895):
    Sk(f'<line x1="{x}" y1="88" x2="{x}" y2="582" stroke="{CREAM}" stroke-opacity="0.85" stroke-width="1"/>')
for name, cx in COLS.items():
    Sk(txt(cx, 104, name, 20, ls=3))

FADER = [(0.00, "−∞"), (0.15, "−30"), (0.28, "−20"), (0.43, "−12"), (0.58, "−6"),
         (0.67, "−3"), (0.75, "0"), (0.875, "+3"), (1.00, "+6")]
TRIM = [(0.0, "−12"), (0.25, "−6"), (0.5, "0"), (0.75, "+6"), (1.0, "+12")]
def knob_scale(cx, cy, marks, minors=()):
    g = []
    for p, lab in marks:
        a = -135 + 270 * p
        x1, y1 = pol(cx, cy, 55, a); x2, y2 = pol(cx, cy, 61, a)
        g.append(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" stroke="{CREAM}" stroke-opacity="0.85" stroke-width="1.6"/>')
        tx, ty = pol(cx, cy, 72, a)
        g.append(txt(tx, ty + 4.2, lab, 12, ls=0))
    for p in minors:
        a = -135 + 270 * p
        x1, y1 = pol(cx, cy, 55, a); x2, y2 = pol(cx, cy, 58, a)
        g.append(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" stroke="{CREAM}" stroke-opacity="0.85" stroke-width="1"/>')
    return "".join(g)
level_scale = lambda cx, cy: knob_scale(cx, cy, FADER, (0.07, 0.215, 0.355, 0.505, 0.8125, 0.9375))

def sel_scale(cx, cy):
    g = []
    if MODO == "original":
        for a, lab in POSICIONES:
            x1, y1 = pol(cx, cy, 40, a); x2, y2 = pol(cx, cy, 46, a)
            g.append(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" stroke="{CREAM}" stroke-opacity="0.85" stroke-width="1.6"/>')
            tx, ty = pol(cx, cy, 59, a)
            anchor = "end" if a == -90 else ("start" if a == 90 else "middle")
            tx += 6 if a == -90 else (-6 if a == 90 else 0)
            g.append(txt(tx, ty + 4.5, lab, 13, ls=0, anchor=anchor))
        return "".join(g)
    for a, lab in POSICIONES:
        x1, y1 = pol(cx, cy, 40, a); x2, y2 = pol(cx, cy, 46, a)
        g.append(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" stroke="{CREAM}" stroke-opacity="0.85" stroke-width="1.6"/>')
        tx, ty = pol(cx, cy, 58, a)
        g.append(txt(tx, ty + 4.2, lab, 12, ls=0))
    return "".join(g)

def escala_chica(cx, cy, marcas, menores):
    g = []
    for p, lab in marcas:
        a = -135 + 270 * p
        x1, y1 = pol(cx, cy, 34, a); x2, y2 = pol(cx, cy, 39, a)
        g.append(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" stroke="{CREAM}" stroke-opacity="0.85" stroke-width="1.5"/>')
        tx, ty = pol(cx, cy, 49, a)
        g.append(txt(tx, ty + 4, lab, 11, ls=0))
    for p in menores:
        a = -135 + 270 * p
        x1, y1 = pol(cx, cy, 34, a); x2, y2 = pol(cx, cy, 37, a)
        g.append(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" stroke="{CREAM}" stroke-opacity="0.85" stroke-width="1"/>')
    return "".join(g)
for cx, nombre in CHICAS:
    if nombre == "PANEO":
        Sk(escala_chica(cx, CH_Y, [(0, "L"), (0.5, "C"), (1, "R")], (0.125, 0.25, 0.375, 0.625, 0.75, 0.875)))
    else:
        Sk(escala_chica(cx, CH_Y, [(0, "−50"), (0.5, "0"), (1, "+50")], (0.125, 0.25, 0.375, 0.625, 0.75, 0.875)))
    Sk(txt(cx, 492, nombre, 12))
for name, cx in COLS.items():
    Sk(level_scale(cx, LVL_Y)); Sk(txt(cx, 388, "NIVEL", 13))
    Sk(txt(cx - 26, TOG_Y + 5, "ACTIVA", 13, anchor="end")); Sk(txt(cx + 26, TOG_Y + 5, "MUTE", 13, anchor="start"))
for cx in (475, 755):
    Sk(sel_scale(cx, SEL_Y)); Sk(txt(cx, 226, "INTERVALO", 13))
Sk(f'<rect x="125" y="147" width="140" height="50" fill="none" stroke="{CREAM}" stroke-opacity="0.85" stroke-width="1.4"/>')
Sk(f'<rect x="130" y="152" width="130" height="40" fill="none" stroke="{CREAM}" stroke-opacity="0.6" stroke-width="0.8"/>')
Sk(txt(195, 177, "SEÑAL DIRECTA", 13, ls=1.5))
Sk(knob_scale(1020, LVL_Y, TRIM, (0.125, 0.375, 0.625, 0.875))); Sk(txt(1020, 388, "SALIDA", 13))
Sk(txt(1086, 249, "CLIP", 13, anchor="end"))
Sk(txt(994, TOG_Y + 5, "IN", 13, anchor="end")); Sk(txt(1046, TOG_Y + 5, "BYPASS", 13, anchor="start"))
Sk(txt(LX, 492, "EFECTO", 12))
A('<g mask="url(#worn)">' + "".join(silk) + '</g>')

A('<g filter="url(#sh)"><rect x="450" y="18" width="300" height="44" rx="2" fill="url(#brass)"/></g>')
A('<rect x="450" y="18" width="300" height="44" rx="2" filter="url(#grain)" opacity="0.5"/>')
A('<rect x="451" y="19" width="298" height="42" rx="2" fill="none" stroke="#5e4c2b" stroke-width="1"/>')
for rx, ry in ((459, 27), (741, 27), (459, 53), (741, 53)):
    A(f'<circle cx="{rx}" cy="{ry}" r="3.5" fill="url(#screw)" stroke="#4a3b20" stroke-width="0.6"/>')
A(txt(600, 49, "HARMONIZER  HS-3", 22, ls=5, fill="#16130e", op=0.9, weight=600, extra='textLength="230" lengthAdjust="spacingAndGlyphs"'))

def nut(cx, cy):
    hexp = " ".join(f"{cx + 14*math.cos(math.radians(60*i)):.1f},{cy + 14*math.sin(math.radians(60*i)):.1f}" for i in range(6))
    return (f'<g filter="url(#sh)"><polygon points="{hexp}" fill="url(#chromeR)" stroke="#4d504f" stroke-width="0.8"/></g>'
            f'<circle cx="{cx}" cy="{cy}" r="7" fill="#3c3f3e"/>')
for cx in list(COLS.values()) + [1020]:
    A(nut(cx, TOG_Y))
A('<g filter="url(#sh)"><rect x="920" y="96" width="200" height="130" rx="6" fill="#151514"/></g>')
A('<rect x="926" y="102" width="188" height="118" rx="3" fill="url(#vuface)"/>')
vu = ['<g clip-path="url(#vuclip)">']
def arc(r, aa, bb):
    x1, y1 = pol(PX, PY, r, aa); x2, y2 = pol(PX, PY, r, bb)
    return f"M {x1:.1f} {y1:.1f} A {r} {r} 0 0 1 {x2:.1f} {y2:.1f}"
a0, a1, ar = ang(10), ang(141.3), ang(100)
vu.append(f'<path d="{arc(R, a0, ar)}" fill="none" stroke="#1C1A16" stroke-width="1.4"/>')
vu.append(f'<path d="{arc(R+2, ar, a1)}" fill="none" stroke="#B3261E" stroke-width="5"/>')
for v, p in [(-20, 10.0), (-10, 31.6), (-7, 44.7), (-5, 56.2), (-3, 70.8), (-2, 79.4), (-1, 89.1), (0, 100.0), (1, 112.2), (2, 125.9), (3, 141.3)]:
    a = ang(p); col = "#B3261E" if v > 0 else "#1C1A16"
    x1, y1 = pol(PX, PY, R, a); x2, y2 = pol(PX, PY, R + 8, a)
    vu.append(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" stroke="{col}" stroke-width="1.6"/>')
    tx, ty = pol(PX, PY, R + 17, a)
    vu.append(txt(tx, ty + 3.5, ("+" if v > 0 else ("−" if v < 0 else "")) + str(abs(v)), 10, ls=0, fill=col, op=1))
for p in (20, 40, 60, 80, 95):
    a = ang(p); x1, y1 = pol(PX, PY, R, a); x2, y2 = pol(PX, PY, R + 4, a)
    vu.append(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" stroke="#1C1A16" stroke-width="0.8"/>')
vu.append(txt(1020, 208, "VU", 24, ls=2, fill="#1C1A16", op=1, weight=600))
vu.append('</g>')
A("".join(vu))
A('<g filter="url(#sh)"><circle cx="1105" cy="244" r="10" fill="url(#chromeR)"/></g>')
A(f'<g filter="url(#sh)"><circle cx="{LX}" cy="{LY}" r="16" fill="url(#chromeR)"/></g>')

def render(svg_body, vb, w_px, path):
    x, y, w, h = vb
    svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{w_px}" height="{round(w_px*h/w)}" '
           f'viewBox="{x} {y} {w} {h}">{defs}{svg_body}</svg>')
    open("/home/claude/gen_hs3/tmp.svg", "w").write(svg)
    subprocess.run(["rsvg-convert", "-w", str(w_px), "/home/claude/gen_hs3/tmp.svg", "-o", path], check=True)

render("".join(bg), (0, 0, W, H), 1920, sys.argv[1])

# ---- Selector "pico de pollo": un cuadro por posición ----
def chicken(cx, cy, a):
    body = "M 0 -46 C 9 -46, 17 -12, 17 8 A 17 17 0 0 1 -17 8 C -17 -12, -9 -46, 0 -46 Z"
    inner = (f'<g transform="translate({cx} {cy}) rotate({a})"><path d="{body}" fill="url(#bakelite)" stroke="#3a3632" stroke-width="1"/>'
             f'<circle cx="0" cy="8" r="11" fill="#1a1715" stroke="#2f2b28" stroke-width="1"/>'
             f'<line x1="0" y1="-40" x2="0" y2="-8" stroke="#F2EDDD" stroke-width="3" stroke-linecap="round"/></g>')
    return f'<g filter="url(#sh)">{inner}</g>'

from PIL import Image
def perilla_chica(cx, cy, val):   # val 0..1
    a = -135 + 270 * val
    x1, y1 = pol(cx, cy, 6, a); x2, y2 = pol(cx, cy, 20, a)
    knurl = "".join(f'<line x1="{pol(cx,cy,26,d)[0]:.1f}" y1="{pol(cx,cy,26,d)[1]:.1f}" x2="{pol(cx,cy,30,d)[0]:.1f}" '
                    f'y2="{pol(cx,cy,30,d)[1]:.1f}" stroke="#5f615e" stroke-width="0.8"/>' for d in range(0, 360, 8))
    return (f'<g filter="url(#sh)"><circle cx="{cx}" cy="{cy}" r="30" fill="url(#alu)"/></g>' + knurl +
            f'<circle cx="{cx}" cy="{cy}" r="30" fill="none" stroke="#4e504d" stroke-width="1"/>'
            f'<circle cx="{cx}" cy="{cy}" r="24" fill="#000" opacity="0.35" filter="url(#soft)"/>'
            f'<circle cx="{cx}" cy="{cy}" r="22" fill="url(#bakelite)"/>'
            f'<circle cx="{cx}" cy="{cy}" r="16" fill="none" stroke="#2c2926" stroke-width="0.8"/>'
            f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" stroke="#F2EDDD" stroke-width="2.4" stroke-linecap="round"/>')
if len(sys.argv) > 4:
    hojas = []
    for i in range(101):
        pth = f"/home/claude/gen_hs3/ch_{i}.png"
        render(perilla_chica(475, CH_Y, i / 100), (430, CH_Y - 45, 90, 90), 144, pth)
        hojas.append(Image.open(pth).convert("RGBA"))
    hoja = Image.new("RGBA", (144 * 10, 144 * 11))
    for i, c in enumerate(hojas):
        hoja.paste(c, ((i % 10) * 144, (i // 10) * 144))
    hoja.save(sys.argv[4], optimize=True)
cuadros = []
for i, (a, _) in enumerate(POSICIONES):
    p = f"/home/claude/gen_hs3/sel_{i}.png"
    render(chicken(475, SEL_Y, a), (420, 117, 110, 110), 176, p)
    cuadros.append(Image.open(p).convert("RGBA"))
cols = 5 if len(cuadros) > 4 else len(cuadros)
filas = (len(cuadros) + cols - 1) // cols
hoja = Image.new("RGBA", (176 * cols, 176 * filas))
for i, c in enumerate(cuadros):
    hoja.paste(c, ((i % cols) * 176, (i // cols) * 176))
hoja.save(sys.argv[2], optimize=True)
print("listo", len(cuadros), "posiciones")
