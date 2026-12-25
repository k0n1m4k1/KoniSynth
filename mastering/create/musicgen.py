# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Genera bocetos de audio a partir de un texto con MusicGen small (el modelo que trae Audacity, ver core/ov.py), o
# continúa un audio. Es material de referencia (color, densidad, instrumentación): lo que se entrega sale de KoniSynth.
# 32 kHz, mono o estéreo. Pesos CC BY-NC 4.0: solo uso no comercial.
#
# Modelo de Copet et al. 2023: el audio se codifica en 4 libros de códigos por canal a 50 tramas/s, cada uno retrasado
# una trama respecto al anterior. Se genera trama a trama con guía sin clasificador y muestreo entre los códigos más
# probables (top-k). El decodificador va en la CPU con la caché de claves y valores en memoria compartida, sin copias.
#
# Uso: python mastering musicgen "dark cinematic strings, slow, 70 bpm" salida.wav [--seconds 15] [--seed 1] [--mono]
# [--continue audio.wav]
import argparse
import unicodedata

import numpy as np

from ..core import ov
from ..core.audio import read, write
from ..core.files import require_new_file

SAMPLE_RATE = 32000  # Hz
FRAME_RATE = 50  # tramas por segundo
SAMPLES_PER_FRAME = SAMPLE_RATE // FRAME_RATE
CODEBOOKS = 4  # por canal
PADDING_CODE = 2048

MAX_FRAMES = 1004  # columnas que caben en la caché del decodificador
LAYERS = 24
HIDDEN = 1024  # tamaño del estado del decodificador
TEXT_HIDDEN = 768  # tamaño de la salida de T5
MAX_TEXT_TOKENS = 64

CONTEXT_FRAMES = 5 * FRAME_RATE  # lo que se escucha del audio anterior para continuarlo
DECODER_FRAMES = 1000  # única longitud que admite el decodificador de audio (20 s)
CROSSFADE_FRAMES = FRAME_RATE


class Tokenizer:
    """T5: SentencePiece unigram, leído del modelo incrustado en musicgen-small-tokenizer.bin (formato protobuf)."""

    FILE_HEADER = 4  # bytes antes del modelo
    PIECE_FIELD = 0x0A  # campo 1 del modelo, repetido: {1: texto, 2: puntuación, 3: tipo}
    SCORE_FIELD = 0x15  # campo 2 de cada pieza, float de 32 bits
    NORMAL_PIECE = 1
    UNKNOWN_ID = 2
    END_ID = 1
    WORD_START = "\u2581"

    def __init__(self):
        with open(ov.model_path("musicgen", "musicgen-small-tokenizer.bin"), "rb") as file:
            self._data = file.read()[self.FILE_HEADER :]
        self.pieces = {}  # texto -> (número, puntuación)
        self._read_pieces()
        lowest_score = min(score for _, score in self.pieces.values())
        self.unknown_score = min(0.0, lowest_score) - 10
        self.longest_piece = max(map(len, self.pieces))

    def _varint(self, position):
        """Entero de longitud variable de protobuf. Devuelve (valor, posición siguiente)."""
        value = shift = 0
        while True:
            byte = self._data[position]
            value |= (byte & 0x7F) << shift
            position += 1
            shift += 7
            if byte < 0x80:
                return value, position

    def _read_pieces(self):
        data = self._data
        position = 0
        number = 0
        while position < len(data) and data[position] == self.PIECE_FIELD:
            size, position = self._varint(position + 1)
            end = position + size
            text_size, position = self._varint(position + 1)
            text = data[position : position + text_size].decode()
            position += text_size
            score = 0.0
            kind = self.NORMAL_PIECE
            while position < end:
                if data[position] == self.SCORE_FIELD:
                    score = float(np.frombuffer(data[position + 1 : position + 5], "<f4")[0])
                    position += 5
                else:
                    kind, position = self._varint(position + 1)
            if kind == self.NORMAL_PIECE:
                self.pieces[text] = (number, score)
            number += 1

    def __call__(self, text):
        """Números de las piezas que mejor cubren el texto (algoritmo de Viterbi), con la marca de fin de frase."""
        words = unicodedata.normalize("NFKC", text).split()
        marked = self.WORD_START + self.WORD_START.join(words)
        # por cada posición, la mejor forma de llegar: (puntuación, posición anterior, pieza usada)
        best = [(0.0, 0, 0)] + [None] * len(marked)
        for end in range(1, len(marked) + 1):
            for start in range(max(0, end - self.longest_piece), end):
                piece = self.pieces.get(marked[start:end])
                if piece is None and end - start == 1:
                    piece = (self.UNKNOWN_ID, self.unknown_score)
                if piece is None:
                    continue
                score = best[start][0] + piece[1]
                if best[end] is None or score > best[end][0]:
                    best[end] = (score, start, piece[0])
        numbers = []
        end = len(marked)
        while end > 0:
            _, start, number = best[end]
            numbers.append(number)
            end = start
        return numbers[::-1] + [self.END_ID]


class MusicGen:
    def __init__(self, stereo=True):
        variant = "stereo" if stereo else "mono"

        def path(*parts):
            return ov.model_path("musicgen", *parts)

        self.channels = 2 if stereo else 1
        self.code_rows = CODEBOOKS * self.channels
        self.tokenizer = Tokenizer()
        self.text_encoder = ov.Model(path("t5.xml"))
        # todo lo que sigue procesa dos secuencias a la vez: con texto y sin él, para la guía
        self.text_projection = ov.Model(
            path(variant, "enc_to_dec_proj.xml"), reshape={"onnx::MatMul_0": (2, MAX_TEXT_TOKENS, TEXT_HIDDEN)}
        )
        self.text_attention = ov.Model(
            path(variant, "initial_cross_attn_kv_producer.xml"),
            reshape={"onnx::MatMul_0": (2, MAX_TEXT_TOKENS, HIDDEN)},
        )
        self.code_embedding = ov.Model(path(variant, "embed_tokens.xml"))
        self.code_head = ov.Model(path(variant, "lm_heads.xml"), reshape={0: (2, 1, HIDDEN)})
        positions = np.fromfile(path(variant, "sinusoidal_positional_embedding_weights_2048_1024.raw"), "f4")
        self.position_embedding = positions.reshape(2048, HIDDEN)
        self._load_decoder(path, variant)

    def _load_decoder(self, path, variant):
        shapes = {
            "input_hidden_states": (2, 1, HIDDEN),
            "encoder_attention_mask": (2, 1, 1, MAX_TEXT_TOKENS),
            "custom_attention_mask": (1, MAX_FRAMES + 1),
        }
        for layer in range(LAYERS):
            # 0 y 1: clave y valor de la atención al audio. 2 y 3: de la atención al texto
            for part in range(4):
                length = MAX_FRAMES if part < 2 else MAX_TEXT_TOKENS
                shapes[f"past_key_value_{layer}_{part}"] = (2, 16, length, 64)
        self.decoder = ov.Model(
            path(variant, "musicgen_decoder_static_int8.xml"),
            reshape=shapes,
            weights=path(variant, "musicgen_decoder_combined_weights_int8.bin"),
        )
        # memoria compartida con el decodificador: escribir aquí cambia sus entradas
        self.decoder_inputs = {name: np.zeros(shape, "f4") for name, shape in shapes.items()}
        for name, array in self.decoder_inputs.items():
            self.decoder.bind(name, array)

    # ---------- texto ----------

    def _set_prompt(self, prompt):
        """Calcula la atención al texto, que es la misma para todas las tramas."""
        tokens = self.tokenizer(prompt)
        count = len(tokens)
        if count > MAX_TEXT_TOKENS:
            raise ValueError(f"texto demasiado largo: {count} fragmentos (máximo {MAX_TEXT_TOKENS})")
        encoded = np.zeros((2, MAX_TEXT_TOKENS, TEXT_HIDDEN), "f4")
        encoded[0, :count] = self.text_encoder(np.array([tokens], np.int64))[0]
        projected = self.text_projection(encoded)
        projected[1] = 0  # la segunda secuencia va sin texto
        projected[0, count:] = 0
        self.text_attention(projected)
        for layer in range(LAYERS):
            for part in range(2):
                source = self.text_attention.out(f"new_key_value_{layer}_{part}", copy=False)
                self.decoder_inputs[f"past_key_value_{layer}_{part + 2}"][:] = source
        mask = self.decoder_inputs["encoder_attention_mask"]
        mask[:] = -np.inf
        mask[..., :count] = 0

    # ---------- generación ----------

    def _sample(self, guidance, top_k, random):
        """Código nuevo de cada libro a partir del último estado del decodificador."""
        state = self.decoder.out("last_hidden_state", copy=False)
        with_text, without_text = self.code_head(state).reshape(2, self.code_rows, -1)
        logits = without_text + guidance * (with_text - without_text)
        smallest_allowed = np.partition(logits, -top_k, 1)[:, -top_k : -top_k + 1]
        logits[logits < smallest_allowed] = -np.inf
        # sumar ruido de Gumbel y tomar el máximo equivale a muestrear de la softmax
        return np.argmax(logits + random.gumbel(size=logits.shape), 1)

    def _generate(self, frame_count, context, guidance, top_k, random, progress):
        """Añade frame_count tramas a context (libros, tramas). Devuelve contexto y tramas nuevas juntos."""
        context_length = 0 if context is None else context.shape[1]
        total = context_length + frame_count
        # cada libro va una trama por detrás del anterior: la columna de una trama es distinta en cada uno
        delay = np.arange(self.code_rows) // self.channels
        columns = np.full((self.code_rows, total + CODEBOOKS), PADDING_CODE, np.int64)
        for row in range(self.code_rows):
            if context_length:
                first = 1 + delay[row]
                columns[row, first : first + context_length] = context[row]

        audio_mask = self.decoder_inputs["custom_attention_mask"]
        audio_mask[:] = -np.inf
        audio_mask[0, -1] = 0
        attention_cache = [
            (self.decoder_inputs[f"past_key_value_{layer}_{part}"], f"new_key_value_{layer}_{part}")
            for layer in range(LAYERS)
            for part in range(2)
        ]
        step_count = total + CODEBOOKS - 1
        for column in range(step_count):
            codes = columns[:, column : column + 1]
            embedded = self.code_embedding(np.stack([codes, codes]))
            self.decoder_inputs["input_hidden_states"][:] = embedded + self.position_embedding[column]
            self.decoder.infer()
            for cache, output_name in attention_cache:
                cache[:, :, column] = self.decoder.out(output_name, copy=False)[:, :, 0]
            audio_mask[0, column] = 0
            # en la columna siguiente solo se generan los libros que no son contexto ni relleno
            following = column + 1
            is_new = (following > context_length + delay) & (following <= total + delay)
            if is_new.any():
                columns[is_new, following] = self._sample(guidance, top_k, random)[is_new]
            if progress:
                progress((column + 1) / step_count)
        return np.stack([columns[row, 1 + delay[row] : 1 + delay[row] + total] for row in range(self.code_rows)])

    # ---------- códigos y audio ----------

    def _decode(self, codes):
        """Códigos (libros, tramas) a audio, en ventanas de 20 s con 1 s de fundido. Una ventana más corta se rellena y
        se recorta."""
        frame_count = codes.shape[1]
        window = min(frame_count, DECODER_FRAMES)
        starts = [0]
        while starts[-1] + window < frame_count:
            starts.append(min(starts[-1] + window - CROSSFADE_FRAMES, frame_count - window))
        model = ov.Model(
            ov.model_path("musicgen", "encodec_20s.xml"),
            reshape={0: (1, 1, CODEBOOKS, DECODER_FRAMES)},
            weights=ov.model_path("musicgen", "encodec_combined_weights.bin"),
        )
        fade_length = CROSSFADE_FRAMES * SAMPLES_PER_FRAME
        ramp = np.linspace(0, 1, fade_length)
        audio = np.zeros((frame_count * SAMPLES_PER_FRAME, self.channels))
        for channel in range(self.channels):
            for start in starts:
                part = codes[channel :: self.channels, start : start + window]
                padded = np.pad(part, ((0, 0), (0, DECODER_FRAMES - window)), "edge")
                decoded = model(padded[None, None])[0, 0][: window * SAMPLES_PER_FRAME].astype("f8")
                first = start * SAMPLES_PER_FRAME
                if start > 0:
                    previous = audio[first : first + fade_length, channel]
                    decoded[:fade_length] = decoded[:fade_length] * ramp + previous * (1 - ramp)
                audio[first : first + len(decoded), channel] = decoded
        return audio

    def encode(self, audio):
        """Códigos de los últimos 5 s de un audio (muestras, canales) a 32 kHz."""
        length = CONTEXT_FRAMES * SAMPLES_PER_FRAME
        if len(audio) < length:
            raise ValueError("para continuar un audio hacen falta al menos 5 s")
        model = ov.Model(
            ov.model_path("musicgen", "encodec_encoder_5s.xml"),
            weights=ov.model_path("musicgen", "encodec_encoder_combined_weights.bin"),
        )
        codes = np.zeros((self.code_rows, CONTEXT_FRAMES), np.int64)
        for channel in range(self.channels):
            signal = np.ascontiguousarray(audio[-length:, channel][None, None], "f4")
            codes[channel :: self.channels] = model(signal)[0, 0]
        return codes

    def __call__(self, prompt, seconds=10, context=None, seed=1, guidance=3.0, top_k=50, progress=None):
        """Audio nuevo (muestras, canales) a 32 kHz. context: códigos de encode, si se continúa un audio. Lo que pasa de
        20 s se hace en ventanas que arrancan con los últimos 5 s ya generados."""
        self._set_prompt(prompt)
        random = np.random.default_rng(seed)
        context_length = 0 if context is None else context.shape[1]
        codes = np.zeros((self.code_rows, 0), np.int64) if context is None else context
        remaining = round(seconds * FRAME_RATE)
        while remaining > 0:
            recent = codes[:, -CONTEXT_FRAMES:] if codes.shape[1] else None
            recent_length = 0 if recent is None else recent.shape[1]
            count = min(remaining, MAX_FRAMES - CODEBOOKS - recent_length)
            generated = self._generate(count, recent, guidance, top_k, random, progress)
            codes = np.concatenate([codes, generated[:, -count:]], 1)
            remaining -= count
        return self._decode(codes)[context_length * SAMPLES_PER_FRAME :]


def main():
    parser = argparse.ArgumentParser(
        prog="mastering musicgen", description="Text-to-music sketches (MusicGen small shipped with Audacity)"
    )
    parser.add_argument("prompt")
    parser.add_argument("dst")
    parser.add_argument("--seconds", type=float, default=10)
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--mono", action="store_true")
    parser.add_argument("--guide", type=float, default=3.0, help="how closely it follows the text")
    parser.add_argument("--topk", type=int, default=50)
    parser.add_argument(
        "--continue", dest="previous", metavar="AUDIO", help="audio to continue (its last 5 s are the context)"
    )
    options = parser.parse_args()
    require_new_file(options.dst)

    generator = MusicGen(stereo=not options.mono)
    context = None
    if options.previous:
        previous, _ = read(options.previous, SAMPLE_RATE)
        if options.mono:
            previous = previous.mean(1, keepdims=True)
        context = generator.encode(previous)
    audio = generator(options.prompt, options.seconds, context, options.seed, options.guide, options.topk)
    peak = np.abs(audio).max()
    write(options.dst, audio * min(1, 0.99 / peak), SAMPLE_RATE)
    print(f"{options.dst}: {len(audio) / SAMPLE_RATE:.1f} s, pico {20 * np.log10(peak + 1e-9):.1f} dBFS")
