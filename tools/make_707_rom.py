# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
"""Reconstruye las 4 ROM de sonido del Roland TR-707 a partir de grabaciones de sus 15 sonidos.

Para quien no tenga los volcados (MAME sí los tiene: roland_tr707.cpp, CRC a196489b, b05302e5, b0bea07f, 9411943a). Mismo
método que tools/make_727_rom.py (ver allí: se deshace la envolvente del aparato, remuestreo polifásico al reloj de la
voz, longitud exacta de la región, normalización a pico 0,98, cuantización sin dither); aquí cambian los sonidos, sus
relojes, sus envolventes y su sitio en las ROM. Son una APROXIMACIÓN: junto a las imágenes se escribe RECONSTRUCTED.txt,
y el motor, al verlo, no aplica el mezclador por canal (las grabaciones ya lo llevan dentro).

Uso:
    python tools/make_707_rom.py <sources.json> <carpeta de salida> [--check]

sources.json: {"bd1": "ruta.wav", "bd2", "sd1", "sd2", "low_tom", "mid_tom", "hi_tom", "rim", "cowbell", "hand_clap",
"tambourine", "hihat": <charles ABIERTO>, "crash", "ride"}. Las rutas relativas se resuelven desde la carpeta del JSON.
Las grabaciones no se incluyen en el repositorio. Las ROM hechas con este guion para desarrollo están en
development-roms/ (ver su README).

Distribución (MAME roland_tr707.cpp; DrumMachine.h Tr727::sounds707; User/Drum Machine/TR-707/RESEARCH.md §2):
    IC34: 0 BD1 (pares) / BD2 (impares) 4096 + 4096 a 25 kHz; 1 SD1 / SD2 igual; 2 Low Tom y 3 Mid Tom, 8192 a 12,5 kHz
    IC35: 4 Hi Tom 8192 a 12,5 kHz; 5 charles 8192 a 25 kHz (cerrado y abierto comparten datos: cambia el VCA);
          6 Rim Shot / Cowbell y 7 Hand Clap / Tambourine, 4096 + 4096 a 25 kHz
    IC19: Crash, IC22: Ride, 32768 a 25 kHz, DAC de 6 bits
Envolventes (RESEARCH.md §3, τ = R·C): BD 221 ms, SD 103 ms, toms 221 ms, RIM/COW 103 ms, HCP/TAMB 221 ms, charles 4,7 s
con el VCA abierto de 185 ms, Crash 470 ms, Ride 387 ms.
"""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import make_727_rom as m  # noqa: E402

R = m.R_MUX
m.VOICES = {
    "bd1":        (25000, 4096, 0.221, R, None),
    "bd2":        (25000, 4096, 0.221, R, None),
    "sd1":        (25000, 4096, 0.103, R, None),
    "sd2":        (25000, 4096, 0.103, R, None),
    "low_tom":    (12500, 8192, 0.221, R, None),
    "mid_tom":    (12500, 8192, 0.221, R, None),
    "hi_tom":     (12500, 8192, 0.221, R, None),
    "hihat":      (25000, 8192, 4.7,   R, 0.185),
    "rim":        (25000, 4096, 0.103, R, None),
    "cowbell":    (25000, 4096, 0.103, R, None),
    "hand_clap":  (25000, 4096, 0.221, R, None),
    "tambourine": (25000, 4096, 0.221, R, None),
    "crash":      (25000, 32768, 0.470, 0.0, None),
    "ride":       (25000, 32768, 0.387, 0.0, None),
}
m.IC34 = [("bd1", "bd2"), ("sd1", "sd2"), ("low_tom",), ("mid_tom",)]
m.IC35 = [("hi_tom",), ("hihat",), ("rim", "cowbell"), ("hand_clap", "tambourine")]
m.FILES = {"ic34": "tr707_reconstructed.ic34", "ic35": "tr707_reconstructed.ic35",
           "ic19": "tr707_reconstructed.ic19", "ic22": "tr707_reconstructed.ic22"}
m.SIX_BIT = ("crash", "ride")
m.IC19, m.IC22 = "crash", "ride"
m.HEADER = [
    "TR-707 sound ROMs: RECONSTRUCTED FROM RECORDINGS, not dumped from the chips.",
    "Made for users without the dumps of the TR-707 sound ROMs. These images follow the layout and encoding of",
    "the originals (MAME roland_tr707.cpp, service notes table 1) with content taken from recordings of a real",
    "unit, so they are an approximation. Do not distribute them.",
]
m.GENERATOR = "tools/make_707_rom.py"

if __name__ == "__main__":
    sys.exit(m.main(sys.argv))
