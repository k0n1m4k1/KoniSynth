# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Oberheim DMX (Engines/Dmx.h). KoniSynth no incluye ninguna ROM: sin ellas, el kit calla. La prueba escribe ROM
# sintéticas, un seno en las 15 EPROM, y comprueba lo que no depende de su contenido: reloj y duración de cada tarjeta,
# los tres volúmenes, el panorama del mezclador, la afinación, los mapas de teclas, el corte entre variaciones y los ritmos.
# Los valores esperados están calculados con los componentes del aparato en User/Drum Machine/Oberheim DMX/HARDWARE.md
import os
import tempfile

import numpy as np

from common import Checker, RENDERS, analysis, render

c = Checker('DMX')
KIT = ['--param=drumModel=4', '--param=drumPattern=0']
CHIPS = ['bass', 'snare', 'hihat', 'tom1', 'tom2', 'perc1', 'perc2', 'crash1', 'crash2', 'crash3', 'crash4',
         'ride1', 'ride2', 'ride3', 'ride4']
CHIP_SIZE = 4096
STEPS_PER_CYCLE = 32  # del seno escrito en las ROM

FIRST_KEY = 36  # mapa de 24 teclas: columnas del panel, de arriba abajo
BASS, SNARE, HIHAT, TOMS_1_3, TOMS_4_6, CYMBAL, PERC_1, PERC_2 = range(8)


def key_note(column, row):
    return FIRST_KEY + 3 * column + row


def mu_law(value):
    """Byte del DAC AM6070 más cercano a un valor de -1 a 1 (Engines/Dmx.h, dacLevel)."""
    codes = np.arange(128)
    levels = (2.0 ** (codes >> 4) * ((codes & 15) + 16.5) - 16.5) / 4015.5
    nearest = int(np.argmin(np.abs(levels - abs(value))))
    return nearest | (0x80 if value >= 0 else 0)


def write_sine_roms(folder):
    angles = 2 * np.pi * np.arange(CHIP_SIZE) / STEPS_PER_CYCLE
    data = bytes(mu_law(0.9 * np.sin(angle)) for angle in angles)
    for chip in CHIPS:
        with open(os.path.join(folder, chip + '.bin'), 'wb') as rom:
            rom.write(data)


def render_stereo(parameters, seconds, notes, name):
    """Devuelve los dos canales, como (muestras, 2), y la frecuencia de muestreo."""
    arguments = KIT + ['--stereo'] + ['--param=' + parameter for parameter in parameters]
    render(arguments, seconds, notes, name, 'Drum Machine')
    signal, rate = analysis.read_wav(os.path.join(RENDERS, name))
    return signal, rate


def strike(column, row, *parameters, seconds=1.0):
    """Una tecla del panel, por el mapa de 24 teclas."""
    note = '%d:0:0.1:100' % key_note(column, row)
    return render_stereo(['dmxNoteMap=1', *parameters], seconds, [note], 'dmx_%d_%d.wav' % (column, row))


def rms(signal):
    return float(np.sqrt(np.mean(np.square(signal))))


def decibels(ratio):
    return 20 * np.log10(max(ratio, 1e-12))


def frequency(signal, rate):
    """Pico del espectro con interpolación parabólica, en Hz."""
    size = 1 << 17
    spectrum = np.log(np.abs(np.fft.rfft(signal * np.hanning(len(signal)), size)) + 1e-12)
    peak = int(np.argmax(spectrum))
    left, centre, right = spectrum[peak - 1:peak + 2]
    return (peak + 0.5 * (left - right) / (left - 2 * centre + right)) * rate / size


def sounding_seconds(signal, rate):
    """Hasta el último instante a menos de 30 dB del máximo."""
    return np.flatnonzero(np.abs(signal) > np.abs(signal).max() * 10 ** (-30 / 20))[-1] / rate


# ----------------------------------------------------------------------------------------------------------------------
# Sin ROM
# ----------------------------------------------------------------------------------------------------------------------

os.environ['KONI_DMX_ROMS'] = tempfile.mkdtemp()
all_keys = ['%d:%.2f:0.05:100' % (FIRST_KEY + index, 0.05 * index) for index in range(24)]
silence, _ = render_stereo(['dmxNoteMap=1'], 1.5, all_keys, 'dmx_norom.wav')
c.check(np.abs(silence).max() == 0.0, 'sin ROM: las 24 teclas en silencio')

# ----------------------------------------------------------------------------------------------------------------------
# Con ROM sintéticas
# ----------------------------------------------------------------------------------------------------------------------

rom_folder = tempfile.mkdtemp()
write_sine_roms(rom_folder)
os.environ['KONI_DMX_ROMS'] = rom_folder

silent_keys = [note for note in range(FIRST_KEY, FIRST_KEY + 24)
               if np.abs(strike((note - FIRST_KEY) // 3, (note - FIRST_KEY) % 3, seconds=0.2)[0]).max() < 1e-3]
c.check(not silent_keys, 'con ROM: suenan las 24 teclas %s' % silent_keys)

# Reloj con el trimmer al centro y duración: pasos de la ROM / frecuencia. Tecla 3 de cada tarjeta. El bombo es el único
# con caída corta en ella (27,4 ms desde el paso 64): llega antes a -30 dB, a los 97 ms
BASS_STEPS = 0.097 * 27179
CLOCKS = {
    'bombo': (BASS, 27179, BASS_STEPS),
    'caja': (SNARE, 40769, 4096),
    'tom 3': (TOMS_1_3, 27179, 4096),
    'crash': (CYMBAL, 27179, 16384),
    'rimshot': (PERC_1, 27179, 2048),
    'palmas': (PERC_2, 19083, 2048),
}
for name, (column, clock, steps) in CLOCKS.items():
    signal, rate = strike(column, 2)
    louder = signal[:, int(np.argmax(np.abs(signal).max(axis=0)))]
    length = sounding_seconds(louder, rate)
    measured = frequency(louder[:int(length * rate)], rate) * STEPS_PER_CYCLE
    c.check(abs(measured / clock - 1) < 0.005, '%s: reloj %.0f Hz (esperado %d)' % (name, measured, clock))
    c.check(abs(length - steps / clock) < 0.006,
            '%s: dura %.0f ms (esperado %.0f)' % (name, 1000 * length, 1000 * steps / clock))

# Los tres volúmenes de la caja, que no lleva caída
snare_levels = [rms(strike(SNARE, row)[0]) for row in range(3)]
for row, expected in ((0, -12.4), (1, -4.7)):
    measured = decibels(snare_levels[row] / snare_levels[2])
    c.check(abs(measured - expected) < 0.2, 'caja %d: %.1f dB (esperado %.1f)' % (row + 1, measured, expected))

# Los toms cambian de tono, no de volumen
tom_tones = [frequency(strike(TOMS_1_3, row)[0][:, 0], 48000) for row in range(3)]
c.check(tom_tones[0] > tom_tones[1] > tom_tones[2], 'toms: del agudo al grave (%.0f, %.0f, %.0f Hz)' % tuple(tom_tones))

# Panorama: izquierda respecto a derecha
PANNING = {'bombo': (BASS, 0.0), 'caja': (SNARE, 7.7), 'charles': (HIHAT, -7.7), 'toms 1-3': (TOMS_1_3, 23.3),
           'toms 4-6': (TOMS_4_6, -23.3), 'platos': (CYMBAL, 7.7), 'perc 1': (PERC_1, 23.3), 'perc 2': (PERC_2, -23.3)}
for name, (column, expected) in PANNING.items():
    signal, _ = strike(column, 2)
    measured = decibels(rms(signal[:, 0]) / rms(signal[:, 1]))
    c.check(abs(measured - expected) < 0.2, '%s: izquierda %+.1f dB (esperado %+.1f)' % (name, measured, expected))
mono, _ = strike(PERC_1, 2, 'dmxMix=1')
stereo, _ = strike(PERC_1, 2)
c.check(np.abs(mono[:, 0] - mono[:, 1]).max() == 0.0, 'mono: los dos canales iguales')
c.check(np.abs(mono[:, 0] - stereo.mean(axis=1)).max() < 1e-5, 'mono: la media de los dos canales')

# Afinación: unos seis semitonos arriba y cinco abajo
centre = frequency(strike(SNARE, 2)[0][:, 0], 48000)
for position, expected in ((0.0, -4.7), (1.0, 6.4)):
    tuned = frequency(strike(SNARE, 2, 'dmxSnareTune=%g' % position)[0][:, 0], 48000)
    semitones = 12 * np.log2(tuned / centre)
    c.check(abs(semitones - expected) < 0.15,
            'afinación a %g: %+.1f semitonos (esperado %+.1f)' % (position, semitones, expected))

# Deslizadores: abajo, silencio; a medio recorrido, menos que arriba
for level in (0.0, 0.5):
    lowered = np.abs(strike(BASS, 2, 'dmxBassLevel=%g' % level)[0]).max()
    full = np.abs(strike(BASS, 2)[0]).max()
    is_right = lowered == 0.0 if level == 0.0 else 0.0 < lowered < 0.5 * full
    c.check(is_right, 'deslizador a %g: %.1f dB' % (level, decibels(lowered / full)))
c.check(np.abs(strike(BASS, 2, 'dmxVolume=0')[0]).max() == 0.0, 'VOLUME abajo: silencio')

# Una tarjeta, un sonido: el charles cerrado corta el abierto
open_then_closed = ['%d:0:0.05:100' % key_note(HIHAT, 2), '%d:0.05:0.05:100' % key_note(HIHAT, 0)]
cut, rate = render_stereo(['dmxNoteMap=1'], 0.5, open_then_closed, 'dmx_cut.wav')
after = slice(int(0.12 * rate), int(0.145 * rate))
alone, _ = strike(HIHAT, 2, seconds=0.5)
c.check(decibels(rms(cut[after]) / rms(alone[after])) < -20, 'el charles cerrado corta el abierto')

# Mapa GM: la velocidad elige entre los volúmenes del aparato. Con Velocity, continua
gm_levels = []
for velocity in (30, 80, 110):
    signal, _ = render_stereo([], 0.5, ['38:0:0.1:%d' % velocity], 'dmx_gm_%d.wav' % velocity)
    gm_levels.append(rms(signal))
ratios = [decibels(level / gm_levels[2]) for level in gm_levels[:2]]
c.check(abs(ratios[0] + 12.4) < 0.2 and abs(ratios[1] + 4.7) < 0.2,
        'GM: caja suave %.1f dB y normal %.1f dB' % tuple(ratios))
half, _ = render_stereo(['drumVelocity=1'], 0.5, ['38:0:0.1:64'], 'dmx_velocity.wav')
measured = decibels(rms(half) / gm_levels[2])
c.check(abs(measured - decibels(64 / 127)) < 0.2, 'Velocity: a 64, %.1f dB' % measured)

# Biblioteca de ritmos y repetición exacta
rhythm, _ = render_stereo(['drumPattern=1'], 2.0, [], 'dmx_rhythm.wav')
again, _ = render_stereo(['drumPattern=1'], 2.0, [], 'dmx_rhythm_2.wav')
is_repeatable = np.array_equal(rhythm, again)
c.check(np.abs(rhythm).max() > 0.01 and is_repeatable, 'ritmo de la biblioteca: suena, y dos veces igual')

# Su secuenciador, con la memoria de fábrica en una carpeta vacía. Lo que hacen las teclas lo prueba dmxtest (KoniBench)
memory_folder = tempfile.mkdtemp()
os.environ['KONISYNTH_RHYTHMS_DIR'] = memory_folder
sequence, _ = render_stereo(['dmxSequence=1'], 3.0, [], 'dmx_sequence.wav')
again, _ = render_stereo(['dmxSequence=1'], 3.0, [], 'dmx_sequence_2.wav')
is_repeatable = np.array_equal(sequence, again)
c.check(np.abs(sequence).max() > 0.01 and is_repeatable, 'secuencia 00: suena, y dos veces igual')
with_list, _ = render_stereo(['dmxSequence=1', 'drumPattern=1'], 3.0, [], 'dmx_sequence_list.wav')
c.check(np.array_equal(sequence, with_list), 'con una secuencia, la lista de ritmos calla')
song, _ = render_stereo(['dmxSong=2'], 3.0, [], 'dmx_song.wav')
c.check(np.abs(song).max() > 0.01, 'canción 01: suena')
stopped, _ = render_stereo([], 1.0, [], 'dmx_stopped.wav')
c.check(np.abs(stopped).max() == 0.0, 'sin secuencia ni canción: silencio')
c.check(not os.path.exists(os.path.join(memory_folder, 'DMX', 'memory.txt')), 'tocar no escribe la memoria en disco')

# Al parar, la continua que queda en el DAC se va sin chasquido
tail, rate = strike(BASS, 2, seconds=2.0)
c.check(np.abs(tail[int(1.6 * rate):]).max() < 1e-4, 'cola: silencio al acabar')

raise SystemExit(c.summary())
