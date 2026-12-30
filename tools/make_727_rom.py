# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
"""Reconstruye las 4 ROM de sonido del Roland TR-727 a partir de grabaciones de sus 15 sonidos.

No existe un volcado público de las ROM del TR-727 (MAME las marca NO_DUMP). Este programa genera imágenes con la
distribución y la codificación de las originales, tal como las describen MAME (roland_tr707.cpp, mb63h114.cpp) y la
tabla del manual de servicio, para que el motor las lea igual que leería un volcado real. Son una APROXIMACIÓN: el
contenido sale de grabaciones, no de los chips. Junto a las imágenes se escribe RECONSTRUCTED.txt, que lo declara.

Uso:
    python tools/make_727_rom.py <sources.json> <carpeta de salida> [--check]

sources.json asocia cada sonido con su grabación (WAV PCM de 16/24/32 bits o float, mono o estéreo):
    {"hi_bongo": "ruta.wav", "low_bongo": ..., "mute_hi_conga": ..., "open_hi_conga": ..., "low_conga": ...,
     "hi_timbale": ..., "low_timbale": ..., "hi_agogo": ..., "low_agogo": ..., "cabasa": ..., "maracas": ...,
     "whistle": <silbato largo>, "quijada": ..., "star_chime": ...}
Las rutas relativas se resuelven desde la carpeta del JSON. Las grabaciones no se incluyen
en el repositorio. Las EPROM hechas con este guion para desarrollo están en development-roms/ (ver su README).

Distribución (MAME roland_tr707.cpp:813-853; tabla 1 del manual de servicio, direcciones 2N / 2N+1):
    IC34 (hn61256p_15179694.ic34): regiones de 8 KiB (voz << 13)
        0 Hi Bongo (direcciones pares) / Low Bongo (impares), 4096 muestras cada uno a 25 kHz
        1 Mute Hi Conga (pares) / Open Hi Conga (impares), 4096 + 4096 a 25 kHz
        2 Low Conga, 8192 a 25 kHz (en el 707 este contador va a 12,5 kHz; en el 727 a 25 kHz)
        3 Hi Timbale, 8192 a 12,5 kHz
    IC35 (hn61256p_15179695.ic35):
        4 Low Timbale, 8192 a 12,5 kHz
        5 Whistle, 8192 a 25 kHz (el corto y el largo comparten datos; cambia su envolvente)
        6 Hi Agogo (pares) / Low Agogo (impares), 4096 + 4096 a 25 kHz
        7 Cabasa (pares) / Maracas (impares), 4096 + 4096 a 25 kHz
    IC19 (hn61256p_15179696.ic19): Quijada, 32768 a 25 kHz
    IC22 (hn61256p_15179697.ic22): Star Chime, 32768 a 25 kHz

Codificación:
    Voces multiplexadas (IC34/IC35): 8 bits sin signo hacia un DAC08 cuya corriente de referencia es la envolvente;
    byte mayor = tensión más negativa (MAME mux_dac_v, :774-797). Si la ROM real es binario desplazado o complemento a
    dos no está publicado: se usa binario desplazado centrado en 0x80 [E].
    Quijada y Star Chime: solo los bits 7..2 llegan a un DAC R-2R de 6 bits (MAME data_w(sample >> 2), :851); los bits
    1..0 quedan a 0. Polaridad no publicada: código mayor = tensión mayor [E].
    El contador se detiene al final de la región y el último byte queda en el DAC: el relleno repite la última muestra.

Proceso por sonido:
    1. Grabación a mono y en coma flotante.
    2. Se deshace la envolvente del aparato, porque la ROM guarda la onda antes del VCA y el motor volverá a aplicarla.
       Voces multiplexadas: g(t) = r + (1 - r) exp(-t / tau), r = 0,10 mA / 2,37 mA (la referencia del DAC08 no llega a
       0 con la envolvente a 0 V, -27,5 dB, calculado en HARDWARE.md §9.4); tau = R x C de la tabla §3. Silbato: además
       el VCA de su envolvente larga (tau 185 ms, valor de MAME). Quijada y Star Chime: VCA de un transistor, tau 470 /
       427 ms. La ganancia de la inversión se limita a MAX_GAIN_DB para no levantar el ruido de fondo [E].
    3. Remuestreo polifásico (scipy.signal.resample_poly, ventana de Kaiser) al reloj de la voz: el filtro
       antialiasing quita lo que está por encima de reloj / 2.
       Después, precompensación en banda de lo que el motor añade al reproducir y la grabación ya trae (retención del
       DAC al reloj de la voz y los pasos bajo de 15,9 y 12,4 kHz): se divide por esa respuesta (hasta +9 dB en reloj / 2).
       Sin ella, los platos salían un 16-20 % más oscuros que la grabación (centroide; TR-707, 2026-12-12).
    4. Longitud exacta de la región: se corta o se rellena repitiendo la última muestra.
    5. Normalización a pico 0,98 de fondo de escala, por sonido: el nivel absoluto de las grabaciones no se conoce [E].
    6. Cuantización por redondeo, sin dither (no hay datos de cómo se masterizaron las originales) [E].

--check decodifica las ROM generadas, las reproduce con el mismo modelo (retención de orden cero al reloj de la voz y
envolvente g(t)) y compara con la grabación limitada a la misma banda: error en dB y t-20 de cada sonido.
"""

import hashlib
import json
import sys
from datetime import date
from fractions import Fraction
from pathlib import Path

import numpy as np
from scipy.io import wavfile
from scipy.signal import resample_poly

R_MUX = 0.10 / 2.37      # residuo de la referencia del DAC08 con la envolvente a 0 V (HARDWARE.md §9.4, calculado)
MAX_GAIN_DB = 27.6       # tope de la inversión de envolvente: el propio residuo de las voces multiplexadas [E]
PEAK = 0.98              # pico tras la normalización [E]
# Etapas que el motor aplica al reproducir (Engines/DrumMachine.h, Tr727::chLp / outLp y la retención del DAC, modo Hold) y
# que la grabación del aparato ya trae: la onda se precompensa en banda para no contarlas dos veces
CH_LP, OUT_LP = 15915.0, 12400.0

# sonido: (reloj Hz, muestras, tau de la envolvente s, residuo, tau del VCA posterior s o None)
VOICES = {
    "hi_bongo":      (25000, 4096, 0.047, R_MUX, None),
    "low_bongo":     (25000, 4096, 0.047, R_MUX, None),
    "mute_hi_conga": (25000, 4096, 0.047, R_MUX, None),
    "open_hi_conga": (25000, 4096, 0.047, R_MUX, None),
    "low_conga":     (25000, 8192, 0.221, R_MUX, None),
    "hi_timbale":    (12500, 8192, 0.221, R_MUX, None),
    "low_timbale":   (12500, 8192, 0.221, R_MUX, None),
    "whistle":       (25000, 8192, 4.7,   R_MUX, 0.185),
    "hi_agogo":      (25000, 4096, 0.221, R_MUX, None),
    "low_agogo":     (25000, 4096, 0.221, R_MUX, None),
    "cabasa":        (25000, 4096, 0.103, R_MUX, None),
    "maracas":       (25000, 4096, 0.103, R_MUX, None),
    "quijada":       (25000, 32768, 0.470, 0.0, None),
    "star_chime":    (25000, 32768, 0.427, 0.0, None),
}

# Regiones de 8 KiB de IC34 (voces 0-3) e IC35 (voces 4-7): un sonido de 8192 o una pareja intercalada (pares, impares)
IC34 = [("hi_bongo", "low_bongo"), ("mute_hi_conga", "open_hi_conga"), ("low_conga",), ("hi_timbale",)]
IC35 = [("low_timbale",), ("whistle",), ("hi_agogo", "low_agogo"), ("cabasa", "maracas")]
FILES = {"ic34": "hn61256p_15179694.ic34", "ic35": "hn61256p_15179695.ic35",
         "ic19": "hn61256p_15179696.ic19", "ic22": "hn61256p_15179697.ic22"}
SIX_BIT = ("quijada", "star_chime")
IC19, IC22 = "quijada", "star_chime"   # sonido de 32768 muestras de cada ROM de 6 bits
# Cabecera de RECONSTRUCTED.txt (tools/make_707_rom.py la sustituye)
HEADER = [
    "TR-727 sound ROMs: RECONSTRUCTED FROM RECORDINGS, not dumped from the chips.",
    "No dump of the TR-727 sound ROMs has been published (MAME: NO_DUMP). These images follow the layout and",
    "encoding of the originals (MAME roland_tr707.cpp, service notes table 1) with content taken from recordings",
    "of a real unit, so they are an approximation. Do not distribute them.",
]
GENERATOR = "tools/make_727_rom.py"


def read_mono(path):
    fs, x = wavfile.read(path)
    if x.dtype.kind == "i":
        x = x.astype(np.float64) / float(np.iinfo(x.dtype).max)
    elif x.dtype.kind == "u":  # 8 bits sin signo
        x = (x.astype(np.float64) - 128.0) / 128.0
    else:
        x = x.astype(np.float64)
    if x.ndim == 2:
        x = x.mean(axis=1)
    return fs, x


def envelope(n, fs, tau, residual, vca_tau):
    # Ganancia del aparato en cada instante desde el disparo (ataque de 4,7-100 us: se desprecia)
    t = np.arange(n) / fs
    g = residual + (1.0 - residual) * np.exp(-t / tau)
    if vca_tau is not None:
        g = g * np.exp(-t / vca_tau)
    return g


def resample(x, fs_in, fs_out):
    ratio = Fraction(fs_out, fs_in).limit_denominator(4096)
    return resample_poly(x, ratio.numerator, ratio.denominator, window=("kaiser", 8.0))


def playback(n, clock):
    """Respuesta del motor por bin de una rfft de n puntos al reloj de la voz: retención de orden cero (|sinc|; su retraso
    de media muestra no se compensa) y los dos pasos bajo de un polo."""
    f = np.fft.rfftfreq(n, 1.0 / clock)
    return np.sinc(f / clock) / ((1.0 + 1j * f / CH_LP) * (1.0 + 1j * f / OUT_LP))


def filtered(y, clock, inverse):
    n = 2 * len(y)  # relleno: sin aliasing circular
    h = playback(n, clock)
    return np.fft.irfft(np.fft.rfft(y, n) * (1.0 / h if inverse else h), n)[:len(y)]


def voice_data(name, fs, x):
    """Onda de la ROM, en [-1, 1], a su reloj y con su longitud exacta."""
    clock, length, tau, residual, vca_tau = VOICES[name]
    onset = int(np.argmax(np.abs(x) > 10 ** (-40 / 20) * np.abs(x).max()))  # primer instante a -40 dB del pico
    x = x[max(0, onset - int(0.0005 * fs)):]                                # 0,5 ms antes del ataque
    g = envelope(len(x), fs, tau, residual, vca_tau)
    g = np.maximum(g, 10 ** (-MAX_GAIN_DB / 20))
    y = filtered(resample(x / g, fs, clock), clock, inverse=True)
    if len(y) >= length:
        y = y[:length]
    else:
        y = np.concatenate([y, np.full(length - len(y), y[-1] if len(y) else 0.0)])
    # La continua no se quita: en el aparato la elimina el filtro paso banda de cada canal
    return y * (PEAK / max(np.abs(y).max(), 1e-12))


def quantise(name, y):
    if name in SIX_BIT:
        code = np.clip(np.round(31.5 + 31.5 * y), 0, 63).astype(np.uint8)
        return (code << 2).astype(np.uint8)
    return np.clip(np.round(127.5 - 127.5 * y), 0, 255).astype(np.uint8)


def dequantise(name, b):
    if name in SIX_BIT:
        return ((b >> 2).astype(np.float64) - 31.5) / 31.5
    return (127.5 - b.astype(np.float64)) / 127.5


def build_bank(regions, data):
    rom = np.zeros(32768, dtype=np.uint8)
    for v, region in enumerate(regions):
        base = v * 8192
        if len(region) == 1:
            rom[base:base + 8192] = data[region[0]]
        else:
            rom[base:base + 8192:2] = data[region[0]]
            rom[base + 1:base + 8192:2] = data[region[1]]
    return rom


def t20(x, fs):
    # Tiempo hasta que la envolvente RMS (5 ms) cae 20 dB por debajo de su máximo
    w = max(1, int(0.005 * fs))
    e = np.sqrt(np.convolve(x * x, np.ones(w) / w, mode="same"))
    i = int(np.argmax(e))
    below = np.nonzero(e[i:] < e[i] * 0.1)[0]
    return (i + below[0]) / fs if len(below) else len(x) / fs


def check(name, fs, x, b):
    """Reproduce la ROM con el modelo y la compara con la grabación limitada a la misma banda."""
    clock, length, tau, residual, vca_tau = VOICES[name]
    y = dequantise(name, b)
    play = resample(filtered(y, clock, inverse=False), clock, fs)  # banda limitada: compara contenido, no las imágenes de la retención
    onset = int(np.argmax(np.abs(x) > 10 ** (-40 / 20) * np.abs(x).max()))
    ref = x[max(0, onset - int(0.0005 * fs)):]
    ref = resample(resample(ref, fs, clock), clock, fs)
    n = min(len(play), len(ref))
    play = play[:n] * envelope(n, fs, tau, residual, vca_tau)
    ref = ref[:n]
    gain = np.dot(play, ref) / max(np.dot(play, play), 1e-12)
    err = ref - gain * play
    snr = 10 * np.log10(np.dot(ref, ref) / max(np.dot(err, err), 1e-20))
    return snr, t20(ref, fs) * 1000, t20(play, fs) * 1000


def sha1(b):
    return hashlib.sha1(bytes(b)).hexdigest()


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    src = Path(argv[1])
    out = Path(argv[2])
    do_check = "--check" in argv[3:]
    sources = json.loads(src.read_text(encoding="utf-8"))
    missing = [k for k in VOICES if k not in sources]
    if missing:
        print("missing sounds in " + str(src) + ": " + ", ".join(missing))
        return 2

    data, audio, info = {}, {}, []
    for name in VOICES:
        path = (src.parent / sources[name]).resolve()
        fs, x = read_mono(path)
        audio[name] = (fs, x)
        data[name] = quantise(name, voice_data(name, fs, x))
        info.append((name, path.name, fs, len(x) / fs, hashlib.sha1(path.read_bytes()).hexdigest()))

    roms = {
        "ic34": build_bank(IC34, data),
        "ic35": build_bank(IC35, data),
        "ic19": data[IC19],
        "ic22": data[IC22],
    }
    out.mkdir(parents=True, exist_ok=True)
    for key, rom in roms.items():
        assert len(rom) == 32768
        (out / FILES[key]).write_bytes(bytes(rom))

    lines = HEADER + [
        "",
        "Generator: " + GENERATOR + " (KoniSynth), " + date.today().isoformat(),
        "",
        "Images (SHA-1):",
    ]
    lines += ["  %s  %s" % (FILES[k], sha1(r)) for k, r in roms.items()]
    lines += ["", "Sources (file, sample rate, length, SHA-1):"]
    lines += ["  %-14s %s  %d Hz  %.3f s  %s" % i for i in info]
    lines += ["", "Method: see the docstring of " + GENERATOR + " (envelope removed, polyphase resampling to the",
              "voice clock, exact region length with the last sample held, peak 0.98, rounding without dither).", ""]
    (out / "RECONSTRUCTED.txt").write_text("\r\n".join(lines), encoding="utf-8", newline="")

    for key, rom in roms.items():
        print("%s  %s" % (FILES[key], sha1(rom)))
    if do_check:
        print("\n%-14s %8s %10s %10s" % ("sound", "SNR dB", "t-20 rec", "t-20 rom"))
        for name in VOICES:
            fs, x = audio[name]
            snr, a, b = check(name, fs, x, data[name])
            print("%-14s %8.1f %8.0f ms %8.0f ms" % (name, snr, a, b))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
