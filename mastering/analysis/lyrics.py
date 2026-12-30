# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Inteligibilidad de la letra: transcribe el audio con Whisper en este equipo y lo compara con la letra esperada. Sin
# letra, solo transcribe.
#
# Medida: aciertos = 1 - WER (distancia de edición entre palabras normalizadas: minúsculas, sin acentos ni puntuación).
#
# --engine faster-whisper (por defecto) descarga su modelo la primera vez. --engine audacity usa los modelos y la
# whisper.dll que trae Audacity, en la CPU: en la GPU (Arc 140V, driver 32.0.101.9261) el modelo base funciona y small
# se queda colgado. El modelo small.en-tdrz (solo Audacity, solo inglés) marca además dónde cambia la persona que habla.
# --voice separa antes la voz del resto de la mezcla.
#
# Uso: python mastering lyrics audio.wav [letra.txt] [--lang es] [--model small] [--start 12.5 --end 60] [--engine
# audacity] [--voice]
import argparse
import ctypes as C
import os
import re
import struct
import unicodedata

import numpy as np

from ..core.audio import read, resample, trim

WHISPER_RATE = 16000  # Hz
DIARIZATION_MODEL = "small.en-tdrz"

_loaded = {}  # modelos y DLL ya cargados, por nombre


class Segment(tuple):
    """(inicio en s, fin en s, texto). turn: después de este segmento habla otra persona (solo con small.en-tdrz)."""

    turn = False


# ---------- comparación con la letra ----------


def normalize(text):
    """Palabras en minúsculas, sin acentos ni puntuación."""
    decomposed = unicodedata.normalize("NFD", text.lower())
    without_accents = "".join(char for char in decomposed if unicodedata.category(char) != "Mn")
    return re.findall(r"[a-zñ0-9']+", without_accents)


def align(expected, heard):
    """Distancia de edición entre dos listas de palabras. Devuelve (errores, palabras esperadas que no se han
    reconocido)."""
    rows, columns = len(expected), len(heard)
    distance = np.zeros((rows + 1, columns + 1), int)
    distance[:, 0] = range(rows + 1)
    distance[0, :] = range(columns + 1)
    for i in range(1, rows + 1):
        for j in range(1, columns + 1):
            differs = expected[i - 1] != heard[j - 1]
            distance[i, j] = min(distance[i - 1, j] + 1, distance[i, j - 1] + 1, distance[i - 1, j - 1] + differs)

    # se recorre el camino de vuelta para saber qué palabras fallan
    missed = []
    i, j = rows, columns
    while i > 0 or j > 0:
        if i > 0 and j > 0:
            differs = expected[i - 1] != heard[j - 1]
            if distance[i, j] == distance[i - 1, j - 1] + differs:
                if differs:
                    missed.append(expected[i - 1])
                i, j = i - 1, j - 1
                continue
        if i > 0 and distance[i, j] == distance[i - 1, j] + 1:
            missed.append(expected[i - 1])
            i -= 1
        else:
            j -= 1
    return int(distance[rows, columns]), missed[::-1]


# ---------- Whisper de Audacity (whisper.cpp con codificador OpenVINO) ----------


class _WhisperParams:
    """whisper_full_params de la whisper.dll de Audacity 3.7.9, como bloque de bytes.

    La estructura se pasa por valor y en Windows x64 eso equivale a un puntero a una copia, que es lo que se le da. Las
    posiciones están medidas en esa DLL: si los valores por defecto no cuadran, es otra versión y no se sigue."""

    SIZE = 512  # bytes reservados, más que la estructura
    KNOWN = 160  # bytes leídos de los valores por defecto
    BEAM_SEARCH = 1

    STRATEGY = 0
    THREADS = 4
    MAX_TEXT_CONTEXT = 8
    FLAGS = slice(20, 28)
    PRINT_PROGRESS = 25
    PRINT_TIMESTAMPS = 27
    TINYDIARIZE = 60
    LANGUAGE = 96
    BEAM_SIZE = 140

    def __init__(self, library, language, model):
        defaults = library.whisper_full_default_params_by_ref(self.BEAM_SEARCH)
        known = C.string_at(defaults, self.KNOWN)
        self.buffer = (C.c_ubyte * self.SIZE).from_buffer_copy(known + bytes(self.SIZE - self.KNOWN))
        self._require_known_layout()
        self._language = C.create_string_buffer((language or "auto").encode())  # la DLL guarda el puntero
        struct.pack_into("<i", self.buffer, self.THREADS, min(8, os.cpu_count() or 4))
        struct.pack_into("<Q", self.buffer, self.LANGUAGE, C.addressof(self._language))
        self.buffer[self.PRINT_PROGRESS] = 0
        self.buffer[self.PRINT_TIMESTAMPS] = 0
        self.buffer[self.TINYDIARIZE] = model == DIARIZATION_MODEL

    def _integer(self, offset):
        return struct.unpack_from("<i", self.buffer, offset)[0]

    def _require_known_layout(self):
        language_pointer = struct.unpack_from("<Q", self.buffer, self.LANGUAGE)[0]
        is_known = (
            self._integer(self.STRATEGY) == self.BEAM_SEARCH
            and self._integer(self.MAX_TEXT_CONTEXT) == 16384
            and bytes(self.buffer[self.FLAGS]) == bytes((0, 1, 0, 0, 0, 1, 0, 1))
            and C.string_at(language_pointer, 3) == b"en\0"
            and self._integer(self.BEAM_SIZE) == 5
        )
        if not is_known:
            raise RuntimeError("whisper.dll de otra versión: usar --engine faster-whisper")


def _whisper_library():
    from ..core import ov

    if "dll" in _loaded:
        return _loaded["dll"]
    library = ov.load_dll("whisper.dll")
    log_callback = C.CFUNCTYPE(None, C.c_int, C.c_char_p, C.c_void_p)
    _loaded["log"] = log_callback(lambda *_: None)  # sin trazas en la consola. Se guarda para que no se libere
    library.whisper_log_set(_loaded["log"], None)
    library.whisper_init_from_file.restype = C.c_void_p
    library.whisper_full_default_params_by_ref.restype = C.c_void_p
    library.whisper_full_get_segment_text.restype = C.c_char_p
    library.whisper_lang_str.restype = C.c_char_p
    library.whisper_full_get_segment_t0.restype = C.c_int64
    library.whisper_full_get_segment_t1.restype = C.c_int64
    library.whisper_full_get_segment_speaker_turn_next.restype = C.c_bool
    _loaded["dll"] = library
    return library


def _whisper_context(library, model, device):
    from ..core import ov

    key = ("audacity", model)
    if key in _loaded:
        return _loaded[key]
    context = C.c_void_p(library.whisper_init_from_file(ov.model_path(f"ggml-{model}.bin").encode()))
    if not context:
        raise RuntimeError(f"whisper.dll no abre el modelo {model}")
    encoder_device, encoder_cache = ov.pick(device).encode(), ov.cache().encode()
    if library.whisper_ctx_init_openvino_encoder(context, None, encoder_device, encoder_cache):
        raise RuntimeError(f"no se carga el codificador OpenVINO de {model}")
    _loaded[key] = context
    return context


def _transcribe_with_audacity(samples, language, model, device="CPU"):
    """samples: mono a 16 kHz. Devuelve (segmentos, idioma)."""
    library = _whisper_library()
    context = _whisper_context(library, model, device)
    if not library.whisper_is_multilingual(context):
        if language not in (None, "en"):
            raise ValueError(f"el modelo {model} solo entiende inglés")
        language = "en"
    params = _WhisperParams(library, language, model)
    samples = np.ascontiguousarray(samples, "f4")
    data = samples.ctypes.data_as(C.c_void_p)
    if library.whisper_full(context, C.byref(params.buffer), data, C.c_int(len(samples))):
        raise RuntimeError("whisper_full ha fallado")

    segments = []
    for i in range(library.whisper_full_n_segments(context)):
        # la DLL da los tiempos en centésimas de segundo
        start = library.whisper_full_get_segment_t0(context, i) / 100
        end = library.whisper_full_get_segment_t1(context, i) / 100
        text = library.whisper_full_get_segment_text(context, i).decode(errors="replace").strip()
        segment = Segment((start, end, text))
        segment.turn = bool(library.whisper_full_get_segment_speaker_turn_next(context, i))
        segments.append(segment)
    detected = library.whisper_lang_str(library.whisper_full_lang_id(context)).decode()
    return segments, detected


# ---------- transcripción ----------


def _faster_whisper(model):
    from faster_whisper import WhisperModel

    if model not in _loaded:
        _loaded[model] = WhisperModel(model, device="cpu", compute_type="int8")
    return _loaded[model]


def _transcribe_with_faster_whisper(samples, language, model, vad):
    found, info = _faster_whisper(model).transcribe(
        samples.astype("f4"), language=language, beam_size=5, vad_filter=vad, condition_on_previous_text=False
    )
    return [Segment((item.start, item.end, item.text.strip())) for item in found], info.language


def transcribe(x, fs, lang=None, model="small", vad=False, engine="faster-whisper"):
    """Devuelve ([Segment], idioma). vad: salta los tramos sin voz (solo faster-whisper)."""
    mono = x.mean(1) if x.ndim == 2 else x
    samples = resample(mono, fs, WHISPER_RATE)
    if engine == "audacity":
        if vad:
            raise ValueError("--vad solo existe en faster-whisper")
        return _transcribe_with_audacity(samples, lang, model)
    if model == DIARIZATION_MODEL:
        raise ValueError(f"{DIARIZATION_MODEL} solo existe con --engine audacity")
    return _transcribe_with_faster_whisper(samples, lang, model, vad)


def words(x, fs, lang=None, model="small"):
    """[(inicio en s, fin en s, palabra)] de lo que se canta o se dice. Los tiempos son aproximados (±0,1 s)."""
    mono = x.mean(1) if x.ndim == 2 else x
    samples = resample(mono, fs, WHISPER_RATE).astype("f4")
    segments, _ = _faster_whisper(model).transcribe(
        samples, language=lang, beam_size=5, vad_filter=True, condition_on_previous_text=False, word_timestamps=True
    )
    return [(word.start, word.end, word.word.strip()) for segment in segments for word in segment.words]


def score(x, fs, text, lang=None, model="small", vad=False, engine="faster-whisper"):
    """Compara lo que se entiende con la letra:
    acc     1 - WER en %, que castiga también lo que el reconocedor inventa
    recall  % de palabras de la letra reconocidas en su sitio"""
    segments, language = transcribe(x, fs, lang, model, vad, engine)
    heard = normalize(" ".join(segment[2] for segment in segments))
    expected = normalize(text)
    errors, missed = align(expected, heard)
    word_count = max(1, len(expected))
    return dict(
        acc=100 * max(0, 1 - errors / word_count),
        recall=100 * (1 - len(missed) / word_count),
        words=len(expected),
        errors=errors,
        missed=missed,
        segments=segments,
        lang=language,
    )


def _print_segments(segments, offset):
    for segment in segments:
        start, end, text = segment
        turn = "   [cambia quien habla]" if segment.turn else ""
        print(f"  {start + offset:6.1f}-{end + offset:6.1f} s  {text}{turn}")


def main():
    parser = argparse.ArgumentParser(prog="mastering lyrics", description="Lyrics intelligibility (Whisper)")
    parser.add_argument("audio")
    parser.add_argument("lyrics", nargs="?", help="text file. Without it, only transcribes")
    parser.add_argument("--lang")
    parser.add_argument("--model", default="small")
    parser.add_argument("--start", type=float, default=0)
    parser.add_argument("--end", type=float)
    parser.add_argument("--vad", action="store_true")
    parser.add_argument("--engine", choices=["faster-whisper", "audacity"], default="faster-whisper")
    parser.add_argument("--voice", action="store_true", help="isolate the vocals first")
    options = parser.parse_args()

    audio, sample_rate = read(options.audio)
    audio = trim(audio, sample_rate, options.start, options.end)
    if options.voice:
        from ..process.separate import separate

        audio = separate(audio, sample_rate)["vocals"]

    settings = (options.lang, options.model, options.vad, options.engine)
    if not options.lyrics:
        segments, language = transcribe(audio, sample_rate, *settings)
        _print_segments(segments, options.start)
        print("idioma", language)
        return
    with open(options.lyrics, encoding="utf-8") as file:
        result = score(audio, sample_rate, file.read(), *settings)
    _print_segments(result["segments"], options.start)
    print(
        f"idioma {result['lang']} · palabras reconocidas {result['recall']:.0f} % · 1 - WER {result['acc']:.0f} %"
        f" ({result['words']} palabras, {result['errors']} errores)"
    )
    print("no se entienden:", " ".join(result["missed"]) or "—")
