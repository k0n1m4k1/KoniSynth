# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Entrada única de las herramientas: python mastering <herramienta> [opciones]. Sin nada más, las lista.
#
# Cada herramienta es un módulo con main(). Solo se importa la que se pide: así check y setup funcionan sin numpy.
import importlib
import os
import sys

TOOLS = {
    "check": ("core.check", "what can be used on this computer and what is missing"),
    "setup": ("core.setup", "install the Python packages and download AI models (asks first)"),
    "devices": ("core.ov", "devices available for the AI models"),
    "analyze": ("analysis.analyze", "loudness, tonal balance, width and energy map of a mix"),
    "reference": ("analysis.reference", "tonal-balance curve of a folder of reference recordings"),
    "lyrics": ("analysis.lyrics", "transcription and lyric intelligibility"),
    "separate": ("process.separate", "split a recording into drums, bass, other and vocals"),
    "voice": ("process.voice", "lead vocal of a song, without music, backing vocals, reverb or noise"),
    "restore": ("process.restore", "rebuild missing highs, or remove noise from a voice"),
    "chain": ("process.chain", "master: KoniSynth effects in stages, then gain and limiter"),
    "samples": ("create.samples", "index and search a sample library"),
    "slice": ("create.slice", "cut a recording into samples"),
    "mix": ("create.mix", "place samples and stems on a timeline"),
    "score": ("create.score", "write a MIDI file from a text score"),
    "musicgen": ("create.musicgen", "sketch from a text prompt"),
    "album": ("release.album", "album tracks, singles and CD image with cue sheet"),
}


def print_tools():
    print("usage: python mastering <tool> [options]   (python mastering <tool> --help)\n")
    for name, (_, description) in TOOLS.items():
        print(f"  {name:10} {description}")


def main():
    for stream in (sys.stdout, sys.stderr):
        stream.reconfigure(encoding="utf-8")
    if len(sys.argv) < 2 or sys.argv[1] in ("-h", "--help"):
        print_tools()
        return
    name = sys.argv.pop(1)
    if name not in TOOLS:
        sys.exit(f"unknown tool {name}, use one of: {', '.join(TOOLS)}")
    module, _ = TOOLS[name]
    try:
        importlib.import_module(f"mastering.{module}").main()
    except (RuntimeError, ValueError, OSError) as error:
        # errores previstos: una línea. Con la variable KONI_DEBUG, la traza completa
        if os.environ.get("KONI_DEBUG"):
            raise
        sys.exit(f"{type(error).__name__}: {error}")


if __name__ == "__main__":
    # la raíz del repositorio, para poder importar el paquete
    sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    main()
