# SPDX-License-Identifier: AGPL-3.0-or-later
"""diapason's icon: the lit jewel of the tuning row, alone on the black vinyl of the Lit theme.

The jewel is drawn as PanelLook::drawPilot draws it (plugin/Look.cpp): a bezel of turned metal, and
inside it a table and a facet on each side split by a small star facet, light from the upper left,
the facet that faces the light carrying the reflection, and the lamp's glow on the table.

    python tools/icon.py                      writes plugin/icon/diapason.svg
    python tools/icon.py --render <chrome>    also renders it with headless Chrome into
                                              plugin/icon/diapason.png (1024 px, for JUCE) and
                                              installer/diapason.ico (16 to 256 px, needs Pillow)
"""

import argparse
import math
import os
import subprocess
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SVG = os.path.join(ROOT, 'plugin', 'icon', 'diapason.svg')
PNG = os.path.join(ROOT, 'plugin', 'icon', 'diapason.png')
ICO = os.path.join(ROOT, 'installer', 'diapason.ico')

DEEP = (255, 145, 0)  # the accent's hue at full saturation and value: the lit lamp
TO_LIGHT = (-0.6, -0.8)


def brighter(c, a):  # juce::Colour::brighter
    a = 1.0 / (1.0 + a)
    return tuple(255 - a * (255 - x) for x in c)


def darker(c, a):  # juce::Colour::darker
    a = 1.0 / (1.0 + a)
    return tuple(x * a for x in c)


def rgb(c):
    return 'rgb(%d,%d,%d)' % tuple(round(x) for x in c)


def pt(p):
    return '%.3f %.3f' % p


def points(ps):
    return ' '.join(pt(p) for p in ps)


def jewel(pts):
    n = len(pts)
    cx = sum(p[0] for p in pts) / n
    cy = sum(p[1] for p in pts) / n
    xs = [p[0] for p in pts]
    ys = [p[1] for p in pts]
    size = max(xs) - min(xs)
    top, bottom = min(ys), max(ys)
    fw = size * 0.075
    poly = points(pts)

    def tone(v):
        return brighter(DEEP, v * 0.8) if v > 0 else darker(DEEP, -v * 0.5)

    t = [(cx + (p[0] - cx) * 0.42, cy + (p[1] - cy) * 0.42) for p in pts]
    mid = [((pts[k][0] + pts[(k + 1) % n][0]) / 2, (pts[k][1] + pts[(k + 1) % n][1]) / 2) for k in range(n)]

    out = []
    out.append(
        '<defs>'
        f'<linearGradient id="metal" gradientUnits="userSpaceOnUse" x1="{cx - size / 2:.3f}" y1="{top:.3f}" '
        f'x2="{cx + size * 0.3:.3f}" y2="{bottom:.3f}"><stop offset="0" stop-color="#f4f3ee"/>'
        '<stop offset=".45" stop-color="#bdbcb5"/><stop offset="1" stop-color="#6f6e69"/></linearGradient>'
        f'<clipPath id="glass"><polygon points="{poly}"/></clipPath>'
        f'<radialGradient id="glow" gradientUnits="userSpaceOnUse" cx="{cx:.3f}" cy="{cy:.3f}" r="{size * 0.45:.3f}">'
        '<stop offset="0" stop-color="#fff4c0" stop-opacity=".85"/><stop offset="1" stop-color="#ffd060" stop-opacity="0"/>'
        '</radialGradient>'
        f'<radialGradient id="halo" gradientUnits="userSpaceOnUse" cx="{cx:.3f}" cy="{cy:.3f}" r="{size * 1.1:.3f}">'
        '<stop offset="0" stop-color="#f2a33a" stop-opacity=".38"/><stop offset="1" stop-color="#f2a33a" stop-opacity="0"/>'
        '</radialGradient>'
        '</defs>')
    # light thrown onto the panel, inside the tile
    out.append(f'<rect x="4" y="4" width="248" height="248" rx="52" fill="url(#halo)"/>')
    # the bezel: its shadow, a black outline, the metal, the dark seam where the glass sits
    out.append(f'<polygon points="{poly}" transform="translate({size * 0.03:.3f} {size * 0.07:.3f})" '
               f'fill="#000" fill-opacity=".45" stroke="#000" stroke-opacity=".45" '
               f'stroke-width="{2 * fw + size * 0.05:.3f}" stroke-linejoin="round"/>')
    out.append(f'<polygon points="{poly}" fill="none" stroke="#000" stroke-opacity=".65" '
               f'stroke-width="{2 * fw + size * 0.035:.3f}" stroke-linejoin="round"/>')
    out.append(f'<polygon points="{poly}" fill="none" stroke="url(#metal)" stroke-width="{2 * fw:.3f}" stroke-linejoin="round"/>')
    out.append(f'<polygon points="{poly}" fill="none" stroke="#060505" stroke-width="{size * 0.05:.3f}" stroke-linejoin="round"/>')

    # the glass
    g = [f'<rect x="{cx - size * 2:.3f}" y="{top - size:.3f}" width="{size * 4:.3f}" height="{size * 3:.3f}" '
         f'fill="{rgb(darker(DEEP, 0.25))}"/>']
    pieces = []
    for k in range(n):
        p, q = pts[k], pts[(k + 1) % n]
        m, tp, tq = mid[k], t[k], t[(k + 1) % n]
        nx, ny = q[1] - p[1], -(q[0] - p[0])
        nl = math.hypot(nx, ny)
        nx, ny = nx / nl, ny / nl
        if nx * (m[0] - cx) + ny * (m[1] - cy) < 0:  # outward
            nx, ny = -nx, -ny
        lit = nx * TO_LIGHT[0] + ny * TO_LIGHT[1]
        low = ny
        face = rgb(tone(0.55 * lit + 0.35 * low))
        left, right = points([p, m, tp]), points([m, q, tq])
        g.append(f'<polygon points="{left}" fill="{face}"/><polygon points="{right}" fill="{face}"/>')
        g.append(f'<polygon points="{points([m, tp, tq])}" fill="{rgb(tone(-0.4 * lit + 0.2 * low + 0.1))}"/>')
        pieces.append((lit, left, right))
    g.append(f'<polygon points="{points(t)}" fill="{rgb(brighter(DEEP, 0.6))}"/>')
    seams = ''.join(f'M{pt(pts[k])}L{pt(t[k])}M{pt(mid[k])}L{pt(t[k])}M{pt(mid[k])}L{pt(t[(k + 1) % n])}' for k in range(n))
    seams += 'M' + 'L'.join(pt(p) for p in t) + 'Z'
    g.append(f'<path d="{seams}" fill="none" stroke="#964600" stroke-opacity=".4" stroke-width="{size * 0.012:.3f}"/>')
    g.append(f'<circle cx="{cx:.3f}" cy="{cy:.3f}" r="{size * 0.45:.3f}" fill="url(#glow)"/>')
    _, left, right = max(pieces, key=lambda piece: piece[0])  # the reflection
    g.append(f'<polygon points="{left}" fill="#fff" fill-opacity=".55"/><polygon points="{right}" fill="#fff" fill-opacity=".2"/>')
    g.append(f'<polygon points="{poly}" fill="none" stroke="#000" stroke-opacity=".45" stroke-width="{size * 0.045:.3f}"/>')
    out.append('<g clip-path="url(#glass)">' + ''.join(g) + '</g>')
    out.append(f'<polygon points="{poly}" fill="none" stroke="#000" stroke-opacity=".7" '
               f'stroke-width="{size * 0.02:.3f}" stroke-linejoin="round"/>')
    return ''.join(out)


def svg():
    r = 86.0
    diamond = [(128.0, 128.0 - r), (128.0 + r, 128.0), (128.0, 128.0 + r), (128.0 - r, 128.0)]
    return ('<svg xmlns="http://www.w3.org/2000/svg" width="256" height="256" viewBox="0 0 256 256">'
            '<rect x="4" y="4" width="248" height="248" rx="52" fill="#121110"/>'
            + jewel(diamond) + '</svg>\n')


def render(chrome):
    from PIL import Image
    with tempfile.TemporaryDirectory() as tmp:
        page = os.path.join(tmp, 'icon.html')
        shot = os.path.join(tmp, 'icon.png')
        with open(SVG, encoding='utf-8') as f:
            body = f.read().replace('width="256" height="256"', 'width="1024" height="1024"', 1)
        with open(page, 'w', encoding='utf-8', newline='') as f:
            f.write('<!doctype html><html><body style="margin:0;background:transparent">' + body + '</body></html>')
        subprocess.run([chrome, '--headless', '--disable-gpu', '--hide-scrollbars', '--no-first-run',
                        '--user-data-dir=' + os.path.join(tmp, 'profile'), '--force-device-scale-factor=1',
                        '--default-background-color=00000000', '--window-size=1024,1024',
                        '--screenshot=' + shot, 'file:///' + page.replace('\\', '/')],
                       check=True, capture_output=True, timeout=120)
        image = Image.open(shot).convert('RGBA')
        image.load()
    if image.size != (1024, 1024):
        raise SystemExit(f'Chrome rendered {image.size}, not 1024x1024')
    image.save(PNG)
    sizes = [(s, s) for s in (16, 20, 24, 32, 40, 48, 64, 128, 256)]
    image.save(ICO, sizes=sizes)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--render', metavar='CHROME', help='path to Chrome, to render the PNG and the ICO')
    args = parser.parse_args()
    os.makedirs(os.path.dirname(SVG), exist_ok=True)
    with open(SVG, 'w', encoding='utf-8', newline='') as f:
        f.write(svg())
    if args.render:
        render(args.render)


if __name__ == '__main__':
    main()
