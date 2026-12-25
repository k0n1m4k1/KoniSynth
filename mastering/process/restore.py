# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Restauración de grabaciones con los modelos que trae Audacity (ver core/ov.py):
#
#   sr       reconstruye los agudos de un audio de banda limitada (AudioSR, difusión latente, Liu et al. 2023).
#   denoise  quita ruido de fondo a una voz, con uno de tres modelos: deepfilternet3 (el de por defecto, Schröter
#            et al. 2023), deepfilternet2 (2022) y denseunet (noise-suppression-denseunet-ll-0001 de Open Model Zoo, que
#            trabaja a 16 kHz).
#
# Los agudos de sr son inventados por el modelo: sirven para escuchar, nunca para medir ni calibrar un sonido. Por
# debajo del corte se deja la señal original y solo se añade la banda nueva. denoise está entrenado con voz hablada: en
# música se come lo que no es voz.
#
# Pre y posproceso contrastados con los efectos de Intel (mod-openvino/audio_sr y noise_suppression/deepfilternet).
#
# Uso: python mastering restore sr entrada.wav salida.wav [--cutoff 8000] [--steps 50] [--speech] [--start 0 --end 20]
#      python mastering restore denoise entrada.wav salida.wav [--limit 20] [--model deepfilternet2]
import argparse

import numpy as np

from ..core import ov
from ..core.audio import read, resample, trim, write
from ..core.files import require_new_file

SAMPLE_RATE = 48000  # Hz: frecuencia de AudioSR y de DeepFilterNet
HALF_SECOND = SAMPLE_RATE // 2


def _is_dual_mono(audio):
    return np.array_equal(audio[:, 0], audio[:, 1])


def _per_channel(audio, process):
    """Aplica process a cada canal. Si los dos son iguales, solo se calcula uno."""
    left = process(audio[:, 0])
    right = left if _is_dual_mono(audio) else process(audio[:, 1])
    return np.stack([left, right], axis=1)


# ---------- sr: extensión de banda con AudioSR ----------

MEL_FFT = 2048
MEL_HOP = 480
MEL_FRAMES = 1024
CHUNK = MEL_FRAMES * MEL_HOP  # muestras por tramo (10,24 s)
LATENT_SCALE = 0.334240138530731201  # escala del espacio latente (ddpm_latent_diffusion.h)
LATENT_SHAPE = (1, 16, 128, 32)
DIFFUSION_STEPS = 1000  # los del entrenamiento
SILENT_MEL = -11.4981  # valor del condicionamiento vacío, para la guía
BANDWIDTH_ENERGY = 0.985  # AudioSR da por útil la banda que reúne el 98,5 % de la magnitud
MAX_CUTOFF = 22000  # Hz: por encima no queda banda que reconstruir


def _magnitude_spectrogram(signal):
    """(muestras,) a (tramas, 1025)."""
    pad = (MEL_FFT - MEL_HOP) // 2
    frames = np.lib.stride_tricks.sliding_window_view(np.pad(signal, pad, "reflect"), MEL_FFT)[::MEL_HOP]
    window = np.hanning(MEL_FFT + 1)[:-1]
    return np.abs(np.fft.rfft(frames * window, axis=1))


def _bandwidth_index(energy):
    """Último índice cuya energía acumulada no llega a BANDWIDTH_ENERGY."""
    accumulated = np.cumsum(energy)
    below = np.nonzero(accumulated < accumulated[-1] * BANDWIDTH_ENERGY)[0]
    return int(below[-1]) if len(below) else 0


def cutoff(audio, fs):
    """Ancho de banda estimado (Hz), con el criterio de AudioSR."""
    mono = resample(audio.mean(1), fs, SAMPLE_RATE)
    spectrum = _magnitude_spectrogram(mono)[:, :1024].sum(0)
    frequency = _bandwidth_index(spectrum) / 1024 * SAMPLE_RATE / 2
    return frequency if frequency >= 1000 else SAMPLE_RATE / 2


def _filter_band(signal, frequency, high=False):
    """Paso bajo, o alto, por FFT y sin desfase. La transición ocupa el 3 % de la frecuencia de corte."""
    spectrum = np.fft.rfft(signal)
    frequencies = np.fft.rfftfreq(len(signal), 1 / SAMPLE_RATE)
    highpass = np.clip((frequencies - frequency) / (0.03 * frequency) + 0.5, 0, 1)
    return np.fft.irfft(spectrum * (highpass if high else 1 - highpass), len(signal))


def _level_below_cutoff(signal, frequency):
    """RMS de la octava anterior al corte: es la que decide el nivel de la banda nueva."""
    band = _filter_band(_filter_band(signal, frequency * 0.9), frequency * 0.4, high=True)
    return np.sqrt((band**2).mean()) + 1e-9


class SuperRes:
    """AudioSR: reconstruye los agudos que faltan."""

    def __init__(self, speech=False, device="auto"):
        device = ov.pick(device)

        def load(*parts):
            return ov.Model(ov.model_path("audiosr", *parts), device)

        self.conditioner = load("vae_feature_extract.xml")
        self.denoiser = load("speech" if speech else "basic", "ddpm.xml")
        self.latent_projection = load("post_quant_conv.xml")
        self.decoder = load("audiosr_decoder.xml")
        self.vocoder = load("vocoder.xml")
        self.mel_filters = np.fromfile(ov.model_path("audiosr", "mel_24000_cpu.raw"), "f4").reshape(256, 1025)
        # calendario coseno de la difusión: cuánta señal queda en cada paso
        time = np.arange(DIFFUSION_STEPS + 1) / DIFFUSION_STEPS + 0.008
        signal_power = np.cos(time / 1.008 * np.pi / 2) ** 2
        self.signal_left = np.cumprod(1 - np.clip(1 - signal_power[1:] / signal_power[:-1], 0, 1))

    def _diffuse(self, condition, steps, guidance, random, progress):
        """Muestreo DDIM con eta = 1. La red predice la velocidad v y la guía exagera el efecto del condicionamiento."""
        no_condition = np.full_like(condition, SILENT_MEL)
        latent = random.standard_normal(LATENT_SHAPE).astype("f4")
        timesteps = np.arange(0, DIFFUSION_STEPS, DIFFUSION_STEPS // steps) + 1
        signal_after = np.concatenate([[self.signal_left[0]], self.signal_left[timesteps[:-1]]])
        for done, i in enumerate(reversed(range(len(timesteps))), start=1):
            timestep = np.array([timesteps[i]], np.int64)
            unguided = self.denoiser(latent, timestep, no_condition)
            velocity = unguided + guidance * (self.denoiser(latent, timestep, condition) - unguided)
            now, after = self.signal_left[timesteps[i]], signal_after[i]
            noise_scale = np.sqrt((1 - after) / (1 - now) * (1 - now / after))
            predicted_noise = np.sqrt(now) * velocity + np.sqrt(1 - now) * latent
            predicted_signal = np.sqrt(now) * latent - np.sqrt(1 - now) * velocity
            direction = np.sqrt(max(0, 1 - after - noise_scale**2)) * predicted_noise
            fresh_noise = noise_scale * random.standard_normal(latent.shape)
            latent = (np.sqrt(after) * predicted_signal + direction + fresh_noise).astype("f4")
            if progress:
                progress(done / len(timesteps))
        return latent

    def _generate_chunk(self, signal, frequency, steps, guidance, random, progress):
        """signal: CHUNK muestras. Devuelve la señal generada, alineada con ella y a su nivel."""
        peak = np.abs(signal).max() + 1e-8
        known_band = _filter_band(signal / peak * 0.5, frequency)
        mel_power = np.maximum(_magnitude_spectrogram(known_band) @ self.mel_filters.T, 1e-5)
        mel = np.log(mel_power).astype("f4")[:MEL_FRAMES]
        latent = self._diffuse(self.conditioner(mel[None]), steps, guidance, random, progress)

        # la parte conocida del espectrograma se repone: solo se inventa lo que falta
        generated_mel = self.decoder(self.latent_projection(latent / LATENT_SCALE))[0, 0]
        known_bins = _bandwidth_index(np.exp(mel).sum(0))
        generated_mel[:, :known_bins] = mel[:, :known_bins]
        generated = self.vocoder(generated_mel.T[None])[0, 0]
        generated = generated[(len(generated) - CHUNK) // 2 :][:CHUNK]

        level = _level_below_cutoff(signal, frequency) / _level_below_cutoff(generated, frequency)
        return generated * float(np.clip(level, 0.1 * peak, 10 * peak))

    def _new_band(self, signal, frequency, steps, guidance, seed, progress):
        """Banda por encima del corte para un canal entero, en tramos que se funden durante medio segundo."""
        band = np.zeros_like(signal)
        starts = range(0, max(1, len(signal) - HALF_SECOND), CHUNK - HALF_SECOND)
        ramp = np.linspace(0, 1, HALF_SECOND)
        for number, start in enumerate(starts):
            part = signal[start : start + CHUNK]
            if np.abs(part).max() < 1e-5:
                continue  # silencio
            fade = np.ones(CHUNK)
            if start > 0:
                fade[:HALF_SECOND] = ramp
            if start + CHUNK < len(signal):
                fade[-HALF_SECOND:] = ramp[::-1]
            random = np.random.default_rng(seed + number)
            padded = np.pad(part, (0, CHUNK - len(part)))
            generated = self._generate_chunk(padded, frequency, steps, guidance, random, progress)
            band[start : start + len(part)] += (_filter_band(generated, frequency, high=True) * fade)[: len(part)]
        return band

    def __call__(self, audio, fs, frequency=None, steps=50, guidance=3.5, seed=1, progress=None):
        """Devuelve (audio, frecuencia de muestreo, corte usado en Hz). progress recibe la fracción hecha de cada
        tramo."""
        frequency = frequency or cutoff(audio, fs)
        if frequency > MAX_CUTOFF:
            raise ValueError(f"el audio ya llega a {frequency:.0f} Hz: no hay banda que reconstruir")
        original = resample(audio, fs, SAMPLE_RATE).astype("f8")
        new_band = _per_channel(
            original, lambda signal: self._new_band(signal, frequency, steps, guidance, seed, progress)
        )
        return original + new_band, SAMPLE_RATE, frequency


# ---------- denoise: DeepFilterNet 2 y 3 ----------

DF_WINDOW = 960  # muestras (20 ms)
DF_HOP = 480
DF_FRAMES = 3002  # tramas que admite el modelo de una vez (30 s)
DF_CHUNK = (DF_FRAMES - 2) * DF_HOP
DF_CROSSFADE = 2 * SAMPLE_RATE
DF_BINS = 96  # el filtro fino actúa en los primeros 4,8 kHz
DF_TAPS = 5  # tramas que combina el filtro fino
DF_LOOKAHEAD = 2  # tramas (20 ms) que el modelo mira hacia delante
DF_SMOOTHING = 0.99  # media exponencial con la que se normalizan las entradas
# bins de cada una de las 32 bandas ERB
ERB_WIDTHS = np.array([2] * 13 + [5, 5, 7, 7, 8, 10, 12, 13, 15, 18, 20, 24, 28, 31, 37, 42, 50, 56, 67])


class DeepFilterNet:
    """Ganancia por bandas ERB en todo el espectro y, en los primeros 4,8 kHz, un filtro complejo de 5 tramas."""

    def __init__(self, device="auto", model="deepfilternet3"):
        # en la CPU tarda menos: 0,4-1,6 s frente a 2,5 s en la GPU para 14 s de audio
        device = "CPU" if device == "auto" else ov.pick(device)
        self.is_version_2 = model == "deepfilternet2"
        self.encoder = ov.Model(ov.model_path(model, "enc.xml"), device)
        self.erb_decoder = ov.Model(ov.model_path(model, "erb_dec.xml"), device)
        self.filter_decoder = ov.Model(ov.model_path(model, "df_dec.xml"), device)
        # ventana de Vorbis
        slope = np.sin(0.5 * np.pi * (np.arange(DF_WINDOW) + 0.5) / DF_HOP)
        self.window = np.sin(0.5 * np.pi * slope * slope)
        self.band_of_bin = np.repeat(np.arange(len(ERB_WIDTHS)), ERB_WIDTHS)

    def _spectrum(self, signal):
        padded = np.concatenate([np.zeros(DF_HOP), signal, np.zeros(DF_WINDOW)])
        frames = np.lib.stride_tricks.sliding_window_view(padded, DF_WINDOW)[::DF_HOP][:DF_FRAMES]
        return np.fft.rfft(frames * self.window, axis=1) / DF_WINDOW

    def _signal(self, spectrum, length):
        """Inversa de _spectrum, con solape y suma de medias ventanas."""
        frames = np.fft.irfft(spectrum, DF_WINDOW, axis=1, norm="forward") * self.window
        signal = np.zeros((DF_FRAMES + 1) * DF_HOP)
        signal[:-DF_HOP] += frames[:, :DF_HOP].ravel()
        signal[DF_HOP:] += frames[:, DF_HOP:].ravel()
        return signal[DF_HOP : DF_HOP + length]

    @staticmethod
    def _features(spectrum):
        """Entradas del modelo: nivel por banda ERB y espectro complejo de los primeros bins, normalizados con una media
        que se va actualizando trama a trama. Los valores iniciales son los de DeepFilterNet."""
        first_bins = np.concatenate([[0], np.cumsum(ERB_WIDTHS)[:-1]])
        band_power = np.add.reduceat(np.abs(spectrum) ** 2, first_bins, axis=1) / ERB_WIDTHS
        band_level = 10 * np.log10(band_power + 1e-10)
        mean_level = np.linspace(-60, -90, len(ERB_WIDTHS))
        mean_magnitude = np.linspace(0.001, 0.0001, DF_BINS)
        levels = np.zeros((DF_FRAMES, len(ERB_WIDTHS)), "f4")
        bins = np.zeros((DF_FRAMES, DF_BINS), complex)
        for frame in range(DF_FRAMES):
            mean_level = band_level[frame] + DF_SMOOTHING * (mean_level - band_level[frame])
            levels[frame] = (band_level[frame] - mean_level) / 40
            magnitude = np.abs(spectrum[frame, :DF_BINS])
            mean_magnitude = magnitude + DF_SMOOTHING * (mean_magnitude - magnitude)
            bins[frame] = spectrum[frame, :DF_BINS] / np.sqrt(mean_magnitude)
        return levels, bins

    @staticmethod
    def _look_ahead(frames):
        """Adelanta las tramas que el modelo necesita ver por anticipado."""
        return np.concatenate([frames[DF_LOOKAHEAD:], np.zeros_like(frames[:DF_LOOKAHEAD])])

    def _predict(self, spectrum):
        """Devuelve (ganancia por banda ERB, coeficientes complejos del filtro (tramas, bins, tomas))."""
        levels, bins = self._features(spectrum)
        bins = self._look_ahead(bins)
        encoded = self.encoder(self._look_ahead(levels)[None, None], np.stack([bins.real, bins.imag])[None])
        encoded = dict(zip(self.encoder.outputs, encoded))
        band_gain = self.erb_decoder(*[encoded[name] for name in self.erb_decoder.inputs])[0, 0]
        filter_outputs = self.filter_decoder(*[encoded[name] for name in self.filter_decoder.inputs])
        coefficients = filter_outputs[self.filter_decoder.output_index("coefs")][0]
        coefficients = coefficients.reshape(DF_FRAMES, DF_BINS, DF_TAPS, 2)
        return band_gain, coefficients[..., 0] + 1j * coefficients[..., 1]

    def _denoise_chunk(self, signal, limit_db):
        noisy = self._spectrum(signal)
        band_gain, coefficients = self._predict(noisy)
        clean = noisy * band_gain[:, self.band_of_bin]
        # el filtro fino parte del espectro ya atenuado en la versión 2 y del original en la 3
        filter_input = clean if self.is_version_2 else noisy
        history = np.pad(filter_input[:, :DF_BINS], ((2, 2), (0, 0)))
        clean[:, :DF_BINS] = sum(history[tap : tap + DF_FRAMES] * coefficients[:, :, tap] for tap in range(DF_TAPS))
        if limit_db:
            # se deja pasar parte del original: así la atenuación no pasa de limit_db
            kept = 10 ** (-abs(limit_db) / 20)
            clean = clean * (1 - kept) + noisy * kept
        return self._signal(clean, len(signal))

    def _denoise_channel(self, signal, limit_db):
        """Tramos de 30 s con un fundido de 2 s entre ellos."""
        output = np.zeros(len(signal))
        for start in range(0, max(1, len(signal) - DF_CROSSFADE), DF_CHUNK - DF_CROSSFADE):
            part = signal[start : start + DF_CHUNK]
            clean = self._denoise_chunk(np.pad(part, (0, DF_CHUNK - len(part))), limit_db)[: len(part)]
            if start > 0:
                length = min(DF_CROSSFADE, len(part))
                ramp = np.linspace(0, 1, length)
                clean[:length] = clean[:length] * ramp + output[start : start + length] * (1 - ramp)
            output[start : start + len(part)] = clean
        return output

    def __call__(self, audio, fs, limit_db=None):
        """Devuelve (audio, frecuencia de muestreo). limit_db: atenuación máxima."""
        audio = resample(audio, fs, SAMPLE_RATE)
        return _per_channel(audio, lambda signal: self._denoise_channel(signal, limit_db)), SAMPLE_RATE


# ---------- denoise: DenseUNet ----------


class DenseUNet:
    """noise-suppression-denseunet-ll-0001: 16 kHz, bloques de 128 muestras (8 ms) y 39 estados que pasan de un bloque
    al siguiente. A 16 kHz, la salida no tiene nada por encima de 8 kHz."""

    RATE = 16000
    BLOCK = 128

    def __init__(self, device="auto"):
        # con bloques tan cortos, mover los datos a la GPU cuesta más que calcular
        device = "CPU" if device == "auto" else ov.pick(device)
        self.model = ov.Model(ov.model_path("noise-suppression-denseunet-ll-0001.xml"), device)
        self.block = np.zeros((1, self.BLOCK), "f4")
        self.model.bind("input", self.block)
        # cada salida "out_state_x" es la entrada "inp_state_x" del bloque siguiente
        self.states = {}
        for output_name in self.model.outputs:
            if output_name.startswith("out_state_"):
                input_name = output_name.replace("out_", "inp_", 1)
                shape = self.model.shapes[self.model.input_index(input_name)]
                self.states[output_name] = np.zeros(shape, "f4")
                self.model.bind(input_name, self.states[output_name])

    def _reset(self):
        self.block[:] = 0
        for state in self.states.values():
            state[:] = 0

    def _denoise_channel(self, signal):
        self._reset()
        self.model.infer()
        delay = int(self.model.out("delay").ravel()[0])  # muestras de retardo del modelo
        block_count = -(-(len(signal) + delay) // self.BLOCK)
        padded = np.pad(signal, (0, block_count * self.BLOCK - len(signal))).astype("f4")
        output = np.empty_like(padded)
        for start in range(0, len(padded), self.BLOCK):
            part = slice(start, start + self.BLOCK)
            self.block[0] = padded[part]
            self.model.infer()
            output[part] = self.model.out("output", copy=False).ravel()
            for name, state in self.states.items():
                np.copyto(state, self.model.out(name, copy=False))
        return output[delay : delay + len(signal)]

    def __call__(self, audio, fs, limit_db=None):
        """Devuelve (audio, frecuencia de muestreo). limit_db: atenuación máxima."""
        noisy = resample(audio, fs, self.RATE)
        clean = _per_channel(noisy, self._denoise_channel).astype("f8")
        if limit_db:
            kept = 10 ** (-abs(limit_db) / 20)
            clean = clean * (1 - kept) + noisy * kept
        return resample(clean, self.RATE, SAMPLE_RATE), SAMPLE_RATE


DENOISERS = ("deepfilternet3", "deepfilternet2", "denseunet")


def denoiser(model="deepfilternet3", device="auto"):
    if model == "denseunet":
        return DenseUNet(device)
    return DeepFilterNet(device, model)


def main():
    parser = argparse.ArgumentParser(
        prog="mastering restore",
        description="Bandwidth extension and voice denoising with the models shipped with Audacity",
    )
    parser.add_argument("mode", choices=["sr", "denoise"])
    parser.add_argument("src")
    parser.add_argument("dst")
    parser.add_argument("--start", type=float, default=0)
    parser.add_argument("--end", type=float)
    parser.add_argument("--device", default="auto")
    parser.add_argument("--cutoff", type=float, help="sr: bandwidth of the source in Hz (default: estimated)")
    parser.add_argument("--steps", type=int, default=50, help="sr: diffusion steps")
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--speech", action="store_true", help="sr: model trained on speech")
    parser.add_argument("--limit", type=float, help="denoise: maximum attenuation in dB")
    parser.add_argument(
        "--model", choices=DENOISERS, default=DENOISERS[0], help="denoise: model (denseunet works at 16 kHz)"
    )
    options = parser.parse_args()

    require_new_file(options.dst)
    audio, sample_rate = read(options.src)
    audio = trim(audio, sample_rate, options.start, options.end)
    if options.mode == "sr":
        extend = SuperRes(options.speech, options.device)
        audio, sample_rate, frequency = extend(audio, sample_rate, options.cutoff, options.steps, seed=options.seed)
        print(f"banda original hasta {frequency:.0f} Hz, por encima generado")
    else:
        denoise = denoiser(options.model, options.device)
        audio, sample_rate = denoise(audio, sample_rate, options.limit)
    gain = min(1, 0.99 / np.abs(audio).max())
    write(options.dst, audio * gain, sample_rate)
    lowered = f" ({20 * np.log10(gain):.1f} dB para no recortar)" if gain < 1 else ""
    print(f"{options.dst}{lowered}")
