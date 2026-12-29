# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Recursos optimizados de la portada (SEO y velocidad): WebP de la captura grande y de las tarjetas, imagen para redes
# sociales de 1200 x 630 (Open Graph) y favicons a partir del icono de la aplicación. Requiere Pillow; las imágenes
# generadas (web/img) se versionan, así la web se publica sin dependencias. Uso: python web/make_assets.py
# El fondo de la sección Listen (cielo con la Vía Láctea) lo genera milky_way() con numpy y semilla fija; solo ese
# fondo: python web/make_assets.py sky
import os
import sys
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, ".."))
OUT = os.path.join(HERE, "img")
os.makedirs(OUT, exist_ok=True)
PAPER = (244, 239, 228)


def milky_way(w=2560, h=1600, seed=0x5EED):
    """Cielo nocturno sintético: banda de la Vía Láctea en diagonal con filamentos de polvo, núcleo cálido, nebulosas
    rosadas y estrellas con brillo en ley de potencias (más densas en la banda); las más brillantes con picos de
    difracción. Todo procedural y sembrado: el resultado es siempre el mismo."""
    import numpy as np
    rng = np.random.default_rng(seed)
    fy, fx = np.fft.fftfreq(h)[:, None], np.fft.rfftfreq(w)[None, :]

    def blur(a, s):  # gaussiana de sigma s px por FFT (bordes periódicos: no se notan en ruido)
        return np.fft.irfft2(np.fft.rfft2(a) * np.exp(-2 * (np.pi * s) ** 2 * (fx ** 2 + fy ** 2)), s=a.shape)

    def fbm(sig, amp):  # ruido fractal normalizado a 0..1
        n = sum(a * (lambda b: (b - b.mean()) / b.std())(blur(rng.standard_normal((h, w)), s)) for s, a in zip(sig, amp))
        return np.clip(0.5 + n / (2.5 * sum(amp)), 0, 1)

    y, x = np.mgrid[0:h, 0:w].astype("f8")
    ang = np.radians(-22)  # la banda sube hacia la derecha
    d = (x - w / 2) * np.sin(-ang) + (y - h / 2) * np.cos(ang)  # distancia con signo a la línea central (px)
    s = (x - w / 2) * np.cos(ang) + (y - h / 2) * np.sin(ang)  # posición a lo largo de la banda (px)
    f1 = fbm((150, 60, 24, 9, 3.5, 1.5), (1, .75, .5, .35, .22, .12))
    f2 = fbm((90, 35, 12, 4), (1, .6, .4, .2))
    f3 = fbm((210, 80, 30), (1, .6, .3))
    f4 = fbm((40, 15, 6, 2.2), (1, .7, .45, .25))  # polvo fino, a manchas
    core = np.exp(-((s + 420) / 660) ** 2)  # núcleo más brillante y cálido, a la izquierda del centro
    wid = 250 * (1 + .35 * core)
    band = np.exp(-(d / wid) ** 2) * (.25 + 1.05 * f1 ** 1.8) + .2 * np.exp(-(d / (3.2 * wid)) ** 2) * f3
    lane = np.exp(-((d - 25 + 70 * (f3 - .5)) / 50) ** 2) * np.clip((f2 - .35) * 3.2, 0, 1)  # franja de polvo oscura
    dust = np.exp(-(d / (.9 * wid)) ** 2) * np.clip((blur(f4, 1.5) - .5) * 2.6, 0, 1) ** 1.5  # filamentos y nubes oscuras sueltas
    band *= (1 - .85 * lane) * (1 - .5 * dust)
    band *= .5 + .5 * core
    band = np.maximum(band + .6 * (band - blur(band, 18)), 0)  # más contraste local: el polvo se dibuja más nítido
    sky = np.zeros((h, w, 3))
    sky += np.array([3, 5, 14]) / 255 + (y / h)[..., None] * np.array([6, 8, 24]) / 255  # azul noche, más claro abajo
    cool, warm, rose = np.array([.40, .47, .82]), np.array([1., .80, .52]), np.array([.86, .38, .62])
    tint = cool[None, None] * (1 - core[..., None]) + warm[None, None] * core[..., None]
    sky += .36 * band[..., None] * tint
    sky += .05 * (np.exp(-(d / 420) ** 2) * np.clip(f3 - .45, 0, 1) * 2)[..., None] * rose  # nebulosa rosada, tenue
    # Nebulosas de emisión: nudos rosados pequeños a lo largo de la banda
    neb = np.zeros((h, w))
    t = rng.uniform(-w * .6, w * .6, 38); u = rng.normal(0, 120, 38)
    nx, ny = (w / 2 + t * np.cos(ang) - u * np.sin(-ang)).astype(int), (h / 2 + t * np.sin(ang) + u * np.cos(ang)).astype(int)
    ok = (nx >= 0) & (nx < w) & (ny >= 0) & (ny < h)
    np.add.at(neb, (ny[ok], nx[ok]), rng.uniform(.5, 1.5, ok.sum()))
    neb = blur(neb, 3) * 60 + blur(neb, 9) * 140
    sky += np.clip(neb * (.4 + f4), 0, None)[..., None] * rose * .35
    # Estrellas: fondo uniforme + concentración en la banda; brillo en ley de potencias, color según temperatura
    stars = np.zeros((h, w, 3))
    n0, n1 = 13000, 24000
    px, py = rng.uniform(0, w, n0), rng.uniform(0, h, n0)
    t = rng.uniform(-w, w, n1 * 3); u = rng.normal(0, 240, n1 * 3)
    bx, by = w / 2 + t * np.cos(ang) - u * np.sin(-ang), h / 2 + t * np.sin(ang) + u * np.cos(ang)
    ok = (bx >= 0) & (bx < w - 1) & (by >= 0) & (by < h - 1)
    px, py = np.r_[px, bx[ok][:n1]], np.r_[py, by[ok][:n1]]
    lum = np.minimum(rng.pareto(1.4, len(px)) * .06 + .025, 3.0)
    cols = np.array([[.72, .82, 1.], [1., 1., 1.], [1., .9, .76], [1., .76, .56]])[rng.choice(4, len(px), p=[.3, .4, .2, .1])]
    ix, iy = np.minimum(px.astype(int), w - 2), np.minimum(py.astype(int), h - 2)
    ax, ay = px - ix, py - iy
    for dx, dy, wt in ((0, 0, (1 - ax) * (1 - ay)), (1, 0, ax * (1 - ay)), (0, 1, (1 - ax) * ay), (1, 1, ax * ay)):
        np.add.at(stars, (iy + dy, ix + dx), (lum * wt)[:, None] * cols)
    # Picos de difracción (cruz) en las 45 más brillantes, como en las fotos de telescopio
    spikes = np.zeros((h, w, 3))
    for k in np.argsort(lum)[-45:]:
        L = int(14 + 26 * min(1, lum[k] / 2)); o = np.arange(-L, L + 1); fall = lum[k] * .22 * np.exp(-np.abs(o) / (L / 3.5))
        xs, ys = np.clip(ix[k] + o, 0, w - 1), np.clip(iy[k] + o, 0, h - 1)
        np.add.at(spikes, (np.full_like(xs, iy[k]), xs), fall[:, None] * cols[k])
        np.add.at(spikes, (ys, np.full_like(ys, ix[k])), fall[:, None] * cols[k])
    halo = np.stack([blur(stars[..., c], 1.6) for c in range(3)], -1)  # resplandor corto: estrellas nítidas
    sky += stars * 1.1 + halo * 4 + np.stack([blur(spikes[..., c], .7) for c in range(3)], -1)
    img = 1 - np.exp(-np.maximum(sky, 0) * 1.2)  # compresión suave de las luces (la FFT deja valores de -1e-17)
    img = np.clip(img ** (1 / 1.12) * 255 + rng.uniform(-.5, .5, img.shape), 0, 255).astype("uint8")  # ruido contra bandas
    Image.fromarray(img).save(os.path.join(OUT, "milky-way.webp"), "WEBP", quality=82, method=6)

def hull(w=2560, h=1440, seed=0x5EED):
    """Casco de nave en una sola imagen con transparencia (sin teselar ni cuadrícula): juntas curvas, diagonales y
    escalonadas que no se alinean, relieve a ambos lados de cada junta, paneles de acceso de tamaños distintos, remaches
    solo en algunas juntas, pernos, rejillas y una escotilla. Va fija sobre el color del papel; los detalles se
    concentran en los bordes y se atenúan en el centro, donde va el texto."""
    import numpy as np
    from PIL import ImageDraw
    S = 2  # se dibuja al doble y se reduce: bordes suaves
    W, H = w * S, h * S
    brown, white = (120, 95, 55), (255, 255, 255)
    fy, fx = np.fft.fftfreq(H)[:, None], np.fft.rfftfreq(W)[None, :]

    def blur(img, s):
        return np.fft.irfft2(np.fft.rfft2(img) * np.exp(-2 * (np.pi * s) ** 2 * (fx ** 2 + fy ** 2)), s=img.shape)

    def bez(p0, p1, p2, p3, n=80):  # curva de Bézier cúbica muestreada
        t = np.linspace(0, 1, n)[:, None]
        q = (1 - t) ** 3 * np.array(p0) + 3 * (1 - t) ** 2 * t * np.array(p1) + 3 * (1 - t) * t ** 2 * np.array(p2) + t ** 3 * np.array(p3)
        return [tuple(v) for v in q]

    # Juntas (coordenadas de la imagen final). Ninguna cruza de borde a borde ni se alinea con otra
    seams = [
        bez((-10, 330), (420, 330), (640, 120), (770, -10)),
        [(300, 1450), (300, 1080), (360, 1020), (900, 1020), (960, 960), (960, 700)],
        bez((1180, 1450), (1260, 1110), (1650, 990), (2050, 1000)) + [(2570, 1000)],
        [(1620, -10), (1720, 260), (2140, 260), (2200, 200), (2570, 200)],
        [(2250, 1000), (2250, 1450)],
        bez((-10, 1180), (120, 1180), (185, 1260), (190, 1450)),
        [(1080, -10), (1080, 420), (1140, 480), (1500, 480)],
    ]
    rivet_on = {0, 2, 3, 5}
    panels = [(520, 560, 200, 120), (1700, 1150, 160, 90), (80, 470, 92, 150), (2330, 1130, 150, 110)]
    grilles = [(40, 690, 110, 7), (2440, 300, 96, 9), (1560, 1250, 250, 5)]
    hatch = (2190, 690, 86)
    bolts = [(960, 690), (1510, 480), (370, 1032), (1732, 272), (2262, 1012), (1142, 492)]

    # Relieve: máscara de juntas difuminada y desplazada a un lado y al otro (brillo arriba-izquierda, sombra abajo-derecha)
    m = Image.new("L", (W, H)); md = ImageDraw.Draw(m)
    for sm in seams: md.line([(x * S, y * S) for x, y in sm], fill=255, width=3 * S, joint="curve")
    for x, y, pw, ph in panels: md.rounded_rectangle([x * S, y * S, (x + pw) * S, (y + ph) * S], radius=14 * S, outline=255, width=2 * S)
    g = blur(np.asarray(m, "f8") / 255, 9 * S)
    d = 7 * S
    emb = np.roll(g, (d, d), (0, 1)) - np.roll(g, (-d, -d), (0, 1))
    hi, sh = np.clip(emb, 0, None), np.clip(-emb, 0, None)
    hi, sh = .34 * hi / hi.max(), .10 * sh / sh.max()
    lines = Image.new("RGBA", (W, H)); dr = ImageDraw.Draw(lines)

    def path(pts, col, wd, off):
        dr.line([((x + off) * S, (y + off) * S) for x, y in pts], fill=col, width=max(1, int(wd * S)), joint="curve")

    def rivet(x, y, r=2.2):
        x, y = x * S, y * S
        dr.ellipse([x - r * S, y - r * S, x + r * S, y + r * S], fill=brown + (85,))
        dr.ellipse([x - (r * .45 + .6) * S, y - (r * .45 + .6) * S, x + (r * .45 - .6) * S, y + (r * .45 - .6) * S], fill=white + (235,))

    def bolt(x, y):  # perno hexagonal
        pts = [((x + 6.5 * np.cos(t)) * S, (y + 6.5 * np.sin(t)) * S) for t in np.arange(6) * np.pi / 3 + np.pi / 6]
        dr.polygon(pts, fill=brown + (50,), outline=brown + (110,)); rivet(x, y, 2.4)

    for i, sm in enumerate(seams):
        path(sm, brown + (75,), 1.4, 0); path(sm, white + (210,), 1.2, 1.4)
        if i in rivet_on:  # remaches cada 36 px de longitud, a 10 px de la junta, por su lado de sombra
            q = np.array(sm, "f8"); seg = np.hypot(*np.diff(q, axis=0).T); cum = np.r_[0, np.cumsum(seg)]
            for s_ in np.arange(30, cum[-1] - 30, 36):
                k = min(np.searchsorted(cum, s_) - 1, len(seg) - 1); k = max(k, 0); f = (s_ - cum[k]) / max(seg[k], 1e-9)
                p = q[k] + (q[k + 1] - q[k]) * f; tx, ty = (q[k + 1] - q[k]) / max(seg[k], 1e-9)
                nx, ny = -ty, tx
                if nx + ny < 0: nx, ny = -nx, -ny
                if 0 < p[0] < w and 0 < p[1] < h: rivet(p[0] + 10 * nx, p[1] + 10 * ny)
    for x, y, pw, ph in panels:
        for r_, col, o in ((14, brown + (70,), 0), (14, white + (200,), 1.4)):
            dr.rounded_rectangle([(x + o) * S, (y + o) * S, (x + pw + o) * S, (y + ph + o) * S], radius=r_ * S, outline=col, width=int(1.3 * S))
        for a_, b_ in ((x + 10, y + 10), (x + pw - 10, y + 10), (x + 10, y + ph - 10), (x + pw - 10, y + ph - 10)): rivet(a_, b_, 2)
    for gx, gy, gw, n in grilles:  # rejillas: marco redondeado con ranuras grabadas
        for col, o in ((brown + (70,), 0), (white + (190,), 1.4)):
            dr.rounded_rectangle([(gx + o) * S, (gy + o) * S, (gx + gw + o) * S, (gy + n * 16 + 14 + o) * S], radius=10 * S, outline=col, width=int(1.3 * S))
        for k in range(n):
            y = gy + 12 + k * 16
            dr.rounded_rectangle([(gx + 12) * S, y * S, (gx + gw - 12) * S, (y + 6) * S], radius=3 * S, fill=brown + (60,))
            dr.line([(gx + 14) * S, (y + 7) * S, (gx + gw - 14) * S, (y + 7) * S], fill=white + (200,), width=S)
    cx, cy, R = hatch  # escotilla redonda con anillo de 12 pernos
    for r, col, wd in ((R, brown + (75,), 1.4), (R - 1.4, white + (200,), 1.2), (R - 22, brown + (55,), 1.2), (R - 23.2, white + (170,), 1)):
        dr.ellipse([(cx - r) * S, (cy - r) * S, (cx + r) * S, (cy + r) * S], outline=col, width=int(wd * S))
    for t in np.arange(12) * np.pi / 6: rivet(cx + (R - 11) * np.cos(t), cy + (R - 11) * np.sin(t), 2.6)
    for x, y in bolts: bolt(x, y)

    # Composición: relieve (blanco y marrón) y encima las líneas dibujadas
    la = np.asarray(lines, "f8") / 255
    A = np.zeros((H, W)); C = np.zeros((H, W, 3))
    for col, al in ((np.broadcast_to(np.array(white, "f8"), (H, W, 3)), hi), (np.broadcast_to(np.array(brown, "f8"), (H, W, 3)), sh),
                    (la[..., :3] * 255, la[..., 3])):
        out = al + A * (1 - al)
        C = (col * al[..., None] + C * (A * (1 - al))[..., None]) / np.maximum(out, 1e-9)[..., None]; A = out
    xr = np.abs(np.arange(W) / W - .5) * 2  # centro al 55 %, bordes al 100 %
    A *= (.55 + .45 * np.clip((xr - .3) / .5, 0, 1) ** 1.5)[None, :]
    img = np.dstack([np.clip(C, 0, 255), np.clip(A * 255, 0, 255)[..., None]]).astype("uint8")
    Image.fromarray(img, "RGBA").resize((w, h), Image.LANCZOS).save(os.path.join(OUT, "hull.webp"), "WEBP", quality=88, alpha_quality=90, method=6)

if sys.argv[1:] == ["hull"]:
    hull()
    print("hull.webp: %d bytes" % os.path.getsize(os.path.join(OUT, "hull.webp")))
    sys.exit()

if sys.argv[1:] == ["sky"]:
    milky_way()
    print("milky-way.webp: %d bytes" % os.path.getsize(os.path.join(OUT, "milky-way.webp")))
    sys.exit()


def webp(src, dst, width, q=82):
    im = Image.open(src).convert("RGB")
    if im.width > width:
        im = im.resize((width, round(im.height * width / im.width)), Image.LANCZOS)
    im.save(os.path.join(OUT, dst), "WEBP", quality=q, method=6)
    return im.size


sizes = {}
# Ventana a 16:9 sin recortar ni deformar: entera, centrada sobre el color de la placa (franjas laterales)
win169 = Image.open(os.path.join(REPO, "docs", "images", "guides", "window.png")).convert("RGB")
canvas = Image.new("RGB", (round(win169.height * 16 / 9), win169.height), (241, 236, 225))
canvas.paste(win169, ((canvas.width - win169.width) // 2, 0))
canvas.save(os.path.join(OUT, "window.webp"), "WEBP", quality=86, method=6)
sizes["window"] = canvas.size
eng = os.path.join(REPO, "docs", "images", "engines")
for f in sorted(os.listdir(eng)):
    if f.endswith(".png"):
        sizes[f[:-4]] = webp(os.path.join(eng, f), f[:-4] + ".webp", 800)

# Capturas de las guías para las secciones de MIDI / DAW y de educación
gd = os.path.join(REPO, "docs", "images", "guides")
for f in ("midi-mappings", "midi-menu", "play-blocks", "keys-row", "preset-browser", "bpm-transport"):
    sizes[f] = webp(os.path.join(gd, f + ".png"), "guide-" + f + ".webp", 1400)

# Copias WebP de las capturas del manual (docs/images/**.png), a su tamaño: las usa tools/build_docs_site.py --pages
src = os.path.join(REPO, "docs", "images")
for d, _, files in os.walk(src):
    for f in files:
        if f.endswith(".png"):
            dst = os.path.join(HERE, "manual-img", os.path.relpath(os.path.join(d, f), src)[:-4] + ".webp")
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            Image.open(os.path.join(d, f)).convert("RGB").save(dst, "WEBP", quality=82, method=6)

# Open Graph: la ventana sobre papel crema con un margen, 1200 x 630
win = Image.open(os.path.join(REPO, "docs", "images", "guides", "window.png")).convert("RGB")
og = Image.new("RGB", (1200, 630), PAPER)
w = 1080
win = win.resize((w, round(win.height * w / win.width)), Image.LANCZOS)
og.paste(win, ((1200 - w) // 2, 40))
og.save(os.path.join(OUT, "og-image.jpg"), "JPEG", quality=85, optimize=True, progressive=True)

# Favicons
icon = Image.open(os.path.join(REPO, "Resources", "KoniSynth-512.png")).convert("RGBA")
for s, name in ((32, "favicon-32.png"), (180, "apple-touch-icon.png"), (192, "icon-192.png"), (512, "icon-512.png")):
    icon.resize((s, s), Image.LANCZOS).save(os.path.join(OUT, name), optimize=True)
icon.save(os.path.join(OUT, "favicon.ico"), sizes=[(16, 16), (32, 32), (48, 48)])

total = sum(os.path.getsize(os.path.join(OUT, f)) for f in os.listdir(OUT))
print("%d ficheros, %.2f MiB" % (len(os.listdir(OUT)), total / 2**20))
for k in ("midi-mappings", "midi-menu", "play-blocks", "keys-row", "preset-browser", "bpm-transport"): print(k, sizes[k])
