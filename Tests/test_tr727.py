# TR-727 (Engines/DrumMachine.h, Tr727): sin ROM, el kit calla; con las ROM del usuario (KONI_TR727_ROMS_REAL=<carpeta>,
# opcional, como test_mt32.py), cada pad suena con la duración de su región y los dos sonidos de una pareja se cortan.
# Sin esa variable, la segunda parte se salta. KoniSynth no incluye ninguna ROM
import os, tempfile
from common import Checker, render
import numpy as np

c = Checker('TR-727')
KIT = ['--param=drumModel=5', '--param=drumPattern=0']

os.environ['KONI_TR727_ROMS'] = tempfile.mkdtemp()  # carpeta vacía
x, _ = render(KIT, 1.0, ['%d:0:0.2:100' % n for n in range(60, 75)], 'tr727_norom.wav', 'Drum Machine')
c.check(np.abs(x).max() == 0.0, 'sin ROM: los 15 pads en silencio')

real = os.environ.get('KONI_TR727_ROMS_REAL')
if real:
    os.environ['KONI_TR727_ROMS'] = real

    def rms_end(x, fs, db):
        n = int(0.01 * fs)
        env = np.sqrt(np.convolve(x * x, np.ones(n) / n, mode='same'))
        return np.flatnonzero(env > env.max() * 10 ** (db / 20))[-1] / fs

    # Duración de la región (HARDWARE.md §2): bongo alto 4096 / 25 kHz = 164 ms; timbal bajo 8192 / 12,5 kHz = 655 ms;
    # quijada 32768 / 25 kHz = 1311 ms. El sonido no pasa de su región (+15 ms de filtros y ventana)
    for note, name, length in ((60, 'Hi Bongo', 0.164), (66, 'Low Timbale', 0.655), (73, 'Quijada', 1.311)):
        x, fs = render(KIT, 2.0, ['%d:0:0.2:100' % note], 'tr727_%d.wav' % note, 'Drum Machine')
        end = rms_end(x, fs, -60)
        c.check(np.abs(x).max() > 0.01 and end <= length + 0.015, '%s: suena y acaba con su región (%.0f ms; región %.0f ms)'
                % (name, 1000 * end, 1000 * length))
    # Pareja: el bongo bajo a los 50 ms corta el alto (mismo canal). Igual que el bajo solo, desplazado (bit a bit tras 50 ms)
    both, fs = render(KIT, 1.0, ['60:0:0.2:100', '61:0.05:0.2:100'], 'tr727_pair.wav', 'Drum Machine')
    low, _ = render(KIT, 1.0, ['61:0.05:0.2:100'], 'tr727_low.wav', 'Drum Machine')
    k = int(0.06 * fs)
    err = np.abs(both[k:] - low[k:]).max() / max(np.abs(low).max(), 1e-12)
    c.check(err < 0.05, 'pareja de bongos: el bajo corta al alto (diferencia tras el corte %.1f %% del pico)' % (100 * err))
    # Mapa de fábrica (SN p. 13): 73 = quijada, igual que 58 (la nota GM de los ritmos)
    a, _ = render(KIT, 1.5, ['73:0:0.2:100'], 'tr727_73.wav', 'Drum Machine')
    b, _ = render(KIT, 1.5, ['58:0:0.2:100'], 'tr727_58.wav', 'Drum Machine')
    c.check(np.abs(a).max() > 0.01 and np.array_equal(a, b), 'nota 73 (727) = nota 58 (GM): quijada')
    # Deslizador de canal (d727BgLevel, ley lineal): al 50 % el bongo es la mitad exacta (-6,02 dB); los demás canales no cambian
    full, _ = render(KIT, 0.5, ['60:0:0.2:100'], 'tr727_bg100.wav', 'Drum Machine')
    half, _ = render(KIT + ['--param=d727BgLevel=0.5'], 0.5, ['60:0:0.2:100'], 'tr727_bg50.wav', 'Drum Machine')
    ratio = np.abs(half).max() / np.abs(full).max()
    c.check(abs(20 * np.log10(ratio) + 6.02) < 0.05, 'BG al 50 %%: %.2f dB (esperado -6,02)' % (20 * np.log10(ratio)))
    other, _ = render(KIT + ['--param=d727BgLevel=0.5'], 1.0, ['66:0:0.2:100'], 'tr727_ltb_bg50.wav', 'Drum Machine')
    ref, _ = render(KIT, 1.0, ['66:0:0.2:100'], 'tr727_ltb.wav', 'Drum Machine')
    c.check(np.array_equal(other, ref), 'BG no toca el timbal bajo (bit a bit)')
    # Setting B (d727NoteMap=1, notas del TR-707; SN p. 13): 35 = bongo alto, igual que 60 con el mapa de fábrica
    b35, _ = render(KIT + ['--param=d727NoteMap=1'], 0.5, ['35:0:0.2:100'], 'tr727_b35.wav', 'Drum Machine')
    c.check(np.abs(full).max() > 0.01 and np.array_equal(b35, full), 'Setting B: nota 35 = bongo alto (nota 60 del mapa 727)')
    # DAC Smooth: otra señal (sin escalones de retención), mismo nivel (+-1 dB de RMS)
    smooth, _ = render(KIT + ['--param=d727Interp=1'], 0.5, ['60:0:0.2:100'], 'tr727_smooth.wav', 'Drum Machine')
    rms = lambda v: np.sqrt(np.mean(v * v))
    d = 20 * np.log10(rms(smooth) / rms(full))
    c.check(not np.array_equal(smooth, full) and abs(d) < 1.0, 'Smooth: distinto de Hold, RMS %.2f dB respecto a Hold' % d)
else:
    print('  (sin KONI_TR727_ROMS_REAL: solo la prueba sin ROM)')

raise SystemExit(c.summary())
