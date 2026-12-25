# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Curva de referencia del balance tonal: media de las octavas (densidad por octava, alineada en 250 Hz-2 kHz) de una
# carpeta de grabaciones. Solo se guardan los niveles por octava (un JSON), nunca el audio: las grabaciones se quedan
# donde las ponga el usuario.
#
# Uso: python mastering reference <carpeta> <salida.json> [--glob "*.flac"]
import argparse
import glob
import json
import os
import sys

import numpy as np

from ..core.audio import read
from ..core.files import require_new_file
from .analyze import OCTAVES, aligned_density

AUDIO_EXTENSIONS = (".wav", ".flac", ".mp3", ".m4a", ".ogg", ".opus", ".aiff")


def _format_levels(levels, sign="+"):
    return " ".join(f"{level:{sign}5.1f}" for level in levels)


def curve(files):
    """Media y desviación típica del balance tonal de los ficheros (dB por octava)."""
    levels = []
    for path in files:
        audio, sample_rate = read(path, None if path.lower().endswith(".wav") else 48000)
        levels.append(aligned_density(audio, sample_rate))
        print(f"  {os.path.basename(path)}: {_format_levels(levels[-1])}")
    levels = np.array(levels)
    return {
        "octaves": OCTAVES,
        "bands": levels.mean(0).tolist(),
        "spread": levels.std(0).tolist(),
        "n": len(levels),
    }


def main():
    parser = argparse.ArgumentParser(prog="mastering reference", description="Build a tonal-balance reference curve")
    parser.add_argument("folder")
    parser.add_argument("out")
    parser.add_argument("--glob", default="*")
    options = parser.parse_args()

    require_new_file(options.out)
    found = glob.glob(os.path.join(options.folder, options.glob))
    files = sorted(path for path in found if path.lower().endswith(AUDIO_EXTENSIONS))
    if not files:
        sys.exit(f"sin ficheros de audio en {options.folder}")
    result = curve(files)
    with open(options.out, "w", encoding="utf-8") as output:
        json.dump(result, output, indent=1)
    print("media  " + _format_levels(result["bands"]))
    print("desv.  " + _format_levels(result["spread"], sign=""))
