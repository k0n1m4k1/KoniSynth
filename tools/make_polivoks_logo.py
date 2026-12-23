# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
"""Genera el logo ПОЛИВОКС con el emblema de Formanta como SVG (Resources/polivoks/logo.svg) para el rack del Polivoks
(Source/UI/PolivoksPanel.h). Escalable y sin fuentes: es el contorno de la serigrafía, vectorizado de una foto.

Fuente: foto de Wikimedia Commons "Polivoks (closeup).jpg" (3622 x 2415 px; copia privada en
User/Polivoks/Panel/commons_Polivoks_closeup.jpg, sin distribuir). No hay plano del logo: se vectoriza la foto.

Método (unidades: px de la foto, banda del logo x 40-2320, y 0-240):
  1. Gris, cierre en gris de 5 px (borra rayas oscuras finas que cruzan las letras: la grieta de la В y de la С) y
     suavizado gaussiano (sigma 1,5 px) para que el contorno sea continuo.
  2. Isolínea al umbral 150 de 255 (el fondo mide ~60, la serigrafía ~225) con marching squares e interpolación lineal.
  3. Se descartan los contornos de menos de 400 px² (motas de polvo); los ojos del emblema (~110 px²) se conservan
     aparte por su posición (MIN_HOLE).
  4. Douglas-Peucker con tolerancia 0,6 px y salida con fill-rule evenodd (los huecos de О, В, К... salen solos).

    python tools/make_polivoks_logo.py <foto>                 # escribe Resources/polivoks/logo.svg
    python tools/make_polivoks_logo.py <foto> --preview <png>   # además, el SVG rasterizado junto a la foto
"""
import os
import sys

import numpy as np
from PIL import Image, ImageFilter

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Resources', 'polivoks', 'logo.svg')
BAND = (40, 0, 2320, 240)   # x0, y0, x1, y1 de la banda del logo en la foto
LEVEL = 150.0               # umbral de la isolínea (0-255)
MIN_AREA = 400.0            # px²: contornos menores son polvo...
MIN_HOLE = 60.0             # ...salvo huecos dentro del emblema (sus ojos)
EMBLEM_X = 1990.0           # x a partir de la que empieza el emblema (px de la foto)
TOL = 0.6                   # tolerancia de Douglas-Peucker (px)
PAD = 40                    # filas añadidas por encima de la foto (el emblema sale de ella)
CLIP_ROWS = 6               # primeras filas de la foto que se reconstruyen también (borde de la imagen)
BG = 60                     # gris del fondo del panel en la foto


def load(photo):
    src = Image.open(photo).convert('L')
    # La banda empieza PAD px por encima de la foto: el emblema toca el borde superior de la imagen y lo de fuera se
    # rellena con fondo (BG) para reconstruirlo después
    im = Image.new('L', (BAND[2] - BAND[0], BAND[3] - BAND[1] + PAD), BG)
    im.paste(src.crop(BAND), (0, PAD))
    im = im.filter(ImageFilter.MaxFilter(5)).filter(ImageFilter.MinFilter(5))  # cierre: quita rayas oscuras finas
    a = np.asarray(im, dtype=np.float64).copy()
    a = complete_emblem(a)
    return np.asarray(Image.fromarray(a.astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.5)), dtype=np.float64)


def complete_emblem(a):
    """El emblema es simétrico respecto a un giro de 180° alrededor de su centro. La foto lo corta por arriba (las filas
    de antes de y = 0): esas filas se toman de la parte inferior girada. El centro no se deduce del contorno (la foto lo
    deforma: 273 px de ancho por ~240 de alto); se busca el que mejor superpone el emblema con su giro (IoU) en las filas
    con dato, en pasos de medio px."""
    x0 = int(EMBLEM_X - BAND[0])
    missing = PAD + CLIP_ROWS  # filas sin dato fiable: el relleno y las primeras de la foto, recortadas por el borde
    m = a >= LEVEL
    m[:, :x0] = False
    m[:missing] = False
    ys, xs = np.nonzero(m)
    best = (-1.0, 0, 0)
    for S in range(2 * (xs.min() + xs.max()) // 2 - 30, 2 * (xs.min() + xs.max()) // 2 + 31):      # S = 2·cx
        for T in range(2 * missing, 2 * ys.max()):                                                   # T = 2·cy
            xr, yr = S - xs, T - ys
            ok = (xr >= x0) & (xr < a.shape[1]) & (yr >= missing) & (yr < a.shape[0])
            if ok.sum() < 0.5 * len(xs):
                continue
            hit = m[yr[ok], xr[ok]].sum()
            iou = hit / (2 * ok.sum() - hit)
            if iou > best[0]:
                best = (iou, S, T)
    iou, S, T = best
    for y in range(missing):
        yr = T - y
        if 0 <= yr < a.shape[0]:
            for x in range(x0, a.shape[1]):
                xr = S - x
                if x0 <= xr < a.shape[1]:
                    a[y, x] = a[yr, xr]
    print(f'emblema: centro ({S / 2 + BAND[0]:.1f}, {T / 2 - PAD:.1f}) px de la foto, IoU con su giro {iou:.3f}; '
          f'{missing} filas de arriba reconstruidas por simetría')
    return a


def marching_squares(a, level):
    """Isolínea de a en level: lista de polilíneas cerradas (x, y) en px de la banda."""
    h, w = a.shape
    b = a >= level
    segs = {}

    def interp(p, q):
        (y0, x0), (y1, x1) = p, q
        v0, v1 = a[y0, x0], a[y1, x1]
        t = (level - v0) / (v1 - v0) if v1 != v0 else 0.5
        return (round(x0 + t * (x1 - x0), 4), round(y0 + t * (y1 - y0), 4))

    for y in range(h - 1):
        row0, row1 = b[y], b[y + 1]
        for x in range(w - 1):
            idx = (row0[x] << 3) | (row0[x + 1] << 2) | (row1[x + 1] << 1) | row1[x]
            if idx in (0, 15):
                continue
            tl, tr, br, bl = (y, x), (y, x + 1), (y + 1, x + 1), (y + 1, x)
            top, right, bottom, left = (tl, tr), (tr, br), (bl, br), (tl, bl)
            # orientación: lo blanco a la izquierda del sentido de avance
            table = {1: [(bottom, left)], 2: [(right, bottom)], 3: [(right, left)], 4: [(top, right)],
                     5: [(top, left), (bottom, right)] if a[y:y + 2, x:x + 2].mean() >= level else [(top, right), (bottom, left)],
                     6: [(top, bottom)], 7: [(top, left)], 8: [(left, top)], 9: [(bottom, top)],
                     10: [(left, bottom), (right, top)] if a[y:y + 2, x:x + 2].mean() >= level else [(left, top), (right, bottom)],
                     11: [(right, top)], 12: [(left, right)], 13: [(bottom, right)], 14: [(left, bottom)]}
            for e0, e1 in table[idx]:
                p, q = interp(*e0), interp(*e1)
                segs.setdefault(p, []).append(q)  # enlace no dirigido: cada punto de corte toca dos segmentos
                segs.setdefault(q, []).append(p)
    loops = []
    while segs:
        start = next(iter(segs))
        loop, prev, cur = [start], None, start
        while True:
            nbrs = segs.pop(cur, [])
            nxt = next((n for n in nbrs if n != prev and n in segs), None)
            if nxt is None:
                break
            loop.append(nxt)
            prev, cur = cur, nxt
        if len(loop) > 2:
            loops.append(loop)
    return loops


def area(loop):
    p = np.asarray(loop)
    return 0.5 * float(np.dot(p[:, 0], np.roll(p[:, 1], -1)) - np.dot(p[:, 1], np.roll(p[:, 0], -1)))


def simplify(pts, tol):
    """Douglas-Peucker sobre una polilínea abierta."""
    if len(pts) < 3:
        return pts
    p = np.asarray(pts)
    a, b = p[0], p[-1]
    d = b - a
    n = np.hypot(*d)
    r = p - a
    dist = np.abs(d[0] * r[:, 1] - d[1] * r[:, 0]) / n if n > 0 else np.hypot(r[:, 0], r[:, 1])
    i = int(np.argmax(dist))
    if dist[i] <= tol:
        return [pts[0], pts[-1]]
    return simplify(pts[:i + 1], tol)[:-1] + simplify(pts[i:], tol)


def simplify_closed(loop, tol):
    # parte el lazo por el punto más lejano del primero, para que los extremos fijos sean dos esquinas reales
    p = np.asarray(loop)
    far = int(np.argmax(np.hypot(*(p - p[0]).T)))
    return simplify(loop[:far + 1], tol)[:-1] + simplify(loop[far:] + [loop[0]], tol)[:-1]


def trace(photo):
    a = load(photo)
    keep = []
    for loop in marching_squares(a, LEVEL):
        A = abs(area(loop))
        cx = float(np.mean([q[0] for q in loop])) + BAND[0]
        if A >= MIN_AREA or (A >= MIN_HOLE and cx >= EMBLEM_X):
            keep.append(simplify_closed(loop, TOL))
    return keep


def write_svg(loops):
    xs = [q[0] for l in loops for q in l]
    ys = [q[1] for l in loops for q in l]
    x0, y0, x1, y1 = min(xs), min(ys), max(xs), max(ys)
    d = ' '.join('M' + ' L'.join(f'{q[0] - x0:.1f} {q[1] - y0:.1f}' for q in l) + ' Z' for l in loops)
    svg = ('<?xml version="1.0" encoding="utf-8"?>\n'
           '<!-- POLIVOKS logo and Formanta emblem, traced from a photo of the 1982 panel (tools/make_polivoks_logo.py) -->\n'
           f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {x1 - x0:.1f} {y1 - y0:.1f}">\n'
           f'<path fill="#e0e0d6" fill-rule="evenodd" d="{d}"/>\n</svg>\n')
    with open(OUT, 'w', encoding='utf-8', newline='\n') as f:
        f.write(svg)
    return len(svg), sum(len(l) for l in loops), (x1 - x0, y1 - y0)


if __name__ == '__main__':
    loops = trace(sys.argv[1])
    size, npts, (w, h) = write_svg(loops)
    print(f'{len(loops)} contornos, {npts} puntos, {w:.0f} x {h:.0f} px, {size} bytes -> {os.path.normpath(OUT)}')
    if len(sys.argv) >= 4 and sys.argv[2] == '--preview':
        from PIL import ImageDraw
        bh = BAND[3] - BAND[1] + PAD
        img = Image.new('L', (BAND[2] - BAND[0], 2 * bh), 40)
        img.paste(Image.open(sys.argv[1]).convert('L').crop(BAND), (0, PAD))
        mask = Image.new('1', img.size, 0)
        for l in loops:  # evenodd: XOR de cada contorno
            m = Image.new('1', img.size, 0)
            ImageDraw.Draw(m).polygon([(q[0], q[1] + bh) for q in l], fill=1)
            mask = Image.fromarray(np.asarray(mask) ^ np.asarray(m))
        img.paste(225, mask=mask)
        img.save(sys.argv[3])
