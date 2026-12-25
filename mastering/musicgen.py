# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Genera bocetos de audio a partir de un texto con MusicGen small (el modelo que trae Audacity; ver ov.py), o continúa un audio.
# Es material de referencia (color, densidad, instrumentación): lo que se entrega sale de KoniSynth. 32 kHz, mono o estéreo.
# Modelo: Copet et al. 2023. 4 libros de códigos por canal a 50 tramas/s, cada uno retrasado una trama respecto al anterior; guía sin
# clasificador y muestreo top-k. El decodificador va en la CPU con la caché de claves y valores en memoria compartida, sin copias.
# Uso: python mastering/musicgen.py "dark cinematic strings, slow, 70 bpm" salida.wav [--seconds 15] [--seed 1] [--mono] [--continue audio.wav]
import os, sys, argparse, unicodedata
import numpy as np
if __package__ in (None, ''):
    sys.path.insert (0, os.path.dirname (os.path.abspath (__file__)))
import ov
from audio import read, write

FS = 32000; RATE = 50; PAD = 2048; MAXT = 1004; LAYERS = 24; TXT = 64

class Tokenizer:
    """T5: SentencePiece unigram (Viterbi) leído del modelo incrustado en musicgen-small-tokenizer.bin."""
    def __init__ (s):
        b = open (ov.model_path ('musicgen', 'musicgen-small-tokenizer.bin'), 'rb').read()[4:]; i = 0; s.P = {}; s.n = 0; lo = 0.0
        def var (i):
            v = k = 0
            while True:
                c = b[i]; v |= (c & 127) << k; i += 1; k += 7
                if c < 128: return v, i
        while i < len (b) and b[i] == 0x0A:                 # campo 1 repetido: {1: texto, 2: puntuación, 3: tipo}
            n, i = var (i + 1); e = i + n; L, j = var (i + 1); t = b[j:j + L].decode(); j += L; sc = 0.0; ty = 1
            while j < e:
                if b[j] == 0x15: sc = float (np.frombuffer (b[j + 1:j + 5], '<f4')[0]); j += 5
                else: ty, j = var (j + 1)
            if ty == 1: s.P[t] = (s.n, sc); lo = min (lo, sc)
            s.n += 1; i = e
        s.unk = lo - 10; s.L = max (map (len, s.P))
    def __call__ (s, text):
        t = '\u2581' + '\u2581'.join (unicodedata.normalize ('NFKC', text).split()); B = [(0.0, 0, 0)] + [None] * len (t)
        for e in range (1, len (t) + 1):
            for a in range (max (0, e - s.L), e):
                p = s.P.get (t[a:e]) or ((2, s.unk) if e - a == 1 else None)
                if p and (B[e] is None or B[a][0] + p[1] > B[e][0]): B[e] = (B[a][0] + p[1], a, p[0])
        o = []; e = len (t)
        while e: o.append (B[e][2]); e = B[e][1]
        return o[::-1] + [1]                                # 1 = fin de frase

class MusicGen:
    def __init__ (s, stereo=True):
        d = 'stereo' if stereo else 'mono'; p = lambda *f: ov.model_path ('musicgen', *f); s.ch = 2 if stereo else 1; s.K = 4 * s.ch; s.tok = Tokenizer()
        s.t5 = ov.Model (p ('t5.xml')); s.proj = ov.Model (p (d, 'enc_to_dec_proj.xml'), reshape={'onnx::MatMul_0': (2, TXT, 768)})
        s.cross = ov.Model (p (d, 'initial_cross_attn_kv_producer.xml'), reshape={'onnx::MatMul_0': (2, TXT, 1024)}); s.emb = ov.Model (p (d, 'embed_tokens.xml')); s.head = ov.Model (p (d, 'lm_heads.xml'), reshape={0: (2, 1, 1024)})
        s.pos = np.fromfile (p (d, 'sinusoidal_positional_embedding_weights_2048_1024.raw'), 'f4').reshape (2048, 1024)
        R = {'input_hidden_states': (2, 1, 1024), 'encoder_attention_mask': (2, 1, 1, TXT), 'custom_attention_mask': (1, MAXT + 1)}
        R.update ({f'past_key_value_{l}_{i}': (2, 16, MAXT if i < 2 else TXT, 64) for l in range (LAYERS) for i in range (4)})
        s.dec = ov.Model (p (d, 'musicgen_decoder_static_int8.xml'), reshape=R, weights=p (d, 'musicgen_decoder_combined_weights_int8.bin')); s.I = {k: np.zeros (v, 'f4') for k, v in R.items()}
        for k, v in s.I.items(): s.dec.bind (k, v)

    def text (s, prompt):
        ids = s.tok (prompt); n = len (ids)
        if n > TXT: raise ValueError (f'texto demasiado largo: {n} fragmentos (máximo {TXT})')
        h = np.zeros ((2, TXT, 768), 'f4'); h[0, :n] = s.t5 (np.array ([ids], np.int64))[0]; e = s.proj (h); e[1] = 0; e[0, n:] = 0; s.cross (e)
        for l in range (LAYERS):
            for i in range (2): s.I[f'past_key_value_{l}_{i + 2}'][:] = s.cross.out (f'new_key_value_{l}_{i}', False)
        m = s.I['encoder_attention_mask']; m[:] = -np.inf; m[..., :n] = 0

    def tokens (s, n, ctx=None, guide=3.0, topk=50, rng=None, progress=None):
        """n tramas nuevas detrás de ctx (K, m). Devuelve (K, m + n)."""
        m = 0 if ctx is None else ctx.shape[1]; N = m + n; D = np.arange (s.K) // s.ch; X = np.full ((s.K, N + 4), PAD, np.int64); A = s.I['custom_attention_mask']; A[:] = -np.inf; A[0, -1] = 0
        for k in range (s.K):
            if m: X[k, 1 + D[k]:1 + D[k] + m] = ctx[k]
        KV = [(s.I[f'past_key_value_{l}_{i}'], s.dec.outputs.index (f'new_key_value_{l}_{i}')) for l in range (LAYERS) for i in range (2)]; hs = s.dec.outputs.index ('last_hidden_state')
        for c in range (N + 3):
            s.I['input_hidden_states'][:] = s.emb (np.stack ([X[:, c:c + 1]] * 2)) + s.pos[c]; s.dec.infer()
            for a, o in KV: a[:, :, c] = s.dec.out (o, False)[:, :, 0]
            A[0, c] = 0; new = (c + 1 > m + D) & (c + 1 <= N + D)   # libros que se generan en la columna c + 1 (el resto es relleno o contexto)
            if new.any():
                g = s.head (s.dec.out (hs, False)).reshape (2, s.K, -1); g = g[1] + guide * (g[0] - g[1]); g[g < np.partition (g, -topk, 1)[:, -topk:-topk + 1]] = -np.inf
                j = np.argmax (g + rng.gumbel (size=g.shape), 1); X[new, c + 1] = j[new]    # Gumbel-máximo = muestrear de la softmax
            progress and progress ((c + 1) / (N + 3))
        return np.stack ([X[k, 1 + D[k]:1 + D[k] + N] for k in range (s.K)])

    def decode (s, T, W=1000, V=50):                        # ventanas de 20 s con 1 s de fundido; el modelo solo admite 1000 tramas: se rellena y se recorta
        N = T.shape[1]; L = min (N, W); H = FS // RATE; O = np.zeros ((N * H, s.ch)); st = [0]
        while st[-1] + L < N: st.append (min (st[-1] + L - V, N - L))
        m = ov.Model (ov.model_path ('musicgen', 'encodec_20s.xml'), reshape={0: (1, 1, 4, W)}, weights=ov.model_path ('musicgen', 'encodec_combined_weights.bin'))
        for c in range (s.ch):
            for a in st:
                g = m (np.pad (T[c::s.ch, a:a + L], ((0, 0), (0, W - L)), 'edge')[None, None])[0, 0][:L * H].astype ('f8'); n = V * H; b = a * H
                if a: r = np.linspace (0, 1, n); g[:n] = g[:n] * r + O[b:b + n, c] * (1 - r)
                O[b:b + len (g), c] = g
        return O

    def encode (s, x):                                      # últimos 5 s de x (n, canales) a 32 kHz -> (K, 250)
        e = ov.Model (ov.model_path ('musicgen', 'encodec_encoder_5s.xml'), weights=ov.model_path ('musicgen', 'encodec_encoder_combined_weights.bin')); x = x[-5 * FS:]
        if len (x) < 5 * FS: raise ValueError ('para continuar un audio hacen falta al menos 5 s')
        T = np.zeros ((s.K, 250), np.int64)
        for c in range (s.ch): T[c::s.ch] = e (np.ascontiguousarray (x[:, c][None, None], 'f4'))[0, 0]
        return T

    def __call__ (s, prompt, seconds=10, ctx=None, seed=1, guide=3.0, topk=50, progress=None):
        s.text (prompt); rng = np.random.default_rng (seed); T = ctx; m = 0 if ctx is None else ctx.shape[1]; left = round (seconds * RATE)
        while left > 0:                                     # más de 20 s: ventanas que arrancan con los últimos 5 s ya generados
            c = None if T is None else T[:, -250:]; n = min (left, MAXT - 4 - (0 if c is None else c.shape[1])); G = s.tokens (n, c, guide, topk, rng, progress)
            T = G if T is None else np.concatenate ([T, G[:, -n:]], 1); left -= n
        return s.decode (T)[m * FS // RATE:]

if __name__ == '__main__':
    ap = argparse.ArgumentParser (description='Text-to-music sketches (MusicGen small shipped with Audacity)'); ap.add_argument ('prompt'); ap.add_argument ('dst')
    ap.add_argument ('--seconds', type=float, default=10); ap.add_argument ('--seed', type=int, default=1); ap.add_argument ('--mono', action='store_true')
    ap.add_argument ('--guide', type=float, default=3.0); ap.add_argument ('--topk', type=int, default=50); ap.add_argument ('--continue', dest='cont', help='audio to continue (its last 5 s are the context)'); a = ap.parse_args()
    if os.path.exists (a.dst): sys.exit ('ya existe, no se sobrescribe: ' + a.dst)
    g = MusicGen (not a.mono); c = None
    if a.cont:
        x, _ = read (a.cont, FS); c = g.encode (x if not a.mono else x.mean (1, keepdims=True))
    y = g (a.prompt, a.seconds, c, a.seed, a.guide, a.topk); pk = np.abs (y).max(); write (a.dst, y * min (1, .99 / pk), FS); print (f'{a.dst}: {len (y) / FS:.1f} s, pico {20 * np.log10 (pk + 1e-9):.1f} dBFS')
