# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# TR-727 (Engines/DrumMachine.h, Tr727): sin ROM, el kit calla; con las ROM del usuario (KONI_TR727_ROMS_REAL=<carpeta>,
# opcional, como test_mt32.py), cada pad suena con la duración de su región y los dos sonidos de una pareja se cortan.
# Sin esa variable, la segunda parte se salta. KoniSynth no incluye ninguna ROM
import os, tempfile
from common import Checker, render
import numpy as np

c = Checker('TR-727')
KIT = ['--param=drumModel=9', '--param=drumPattern=0']  # 9 desde la PAiA (1), la DMX (4), el SDS-V (6) y el TR-707 (8)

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

    # Memoria de patrones (d727Pattern; rhythms/TR-727/01.mid ... 64.mid) en una carpeta temporal (KONISYNTH_RHYTHMS_DIR).
    # A-1: bongo alto en los pasos 1, 5, 9 y 13, a 120 BPM (semicorchea = 125 ms): golpes a 0, 0,5, 1 y 1,5 s. Fila de
    # acento: paso 5 débil (x), paso 9 fuerte (X). Nivel del firmware (HARDWARE.md §9.9): código del DAC de acento 20 sin
    # acento, 20 + pos débil, tabla FF28h fuerte (56 con AC al máximo, pos 15), proporcional al código
    import shutil
    from common import RENDERS
    import struct

    def varlen(n):
        out = [n & 0x7f]
        n >>= 7
        while n:
            out.insert(0, (n & 0x7f) | 0x80)
            n >>= 7
        return bytes(out)

    def write_midi(path, name, steps, per_beat, notes, texts=(), head='', ticks=()):
        """MIDI tipo 0 como el que guarda KoniSynth (igual que test_rhythms.py): notes = [(paso, canal, nota, velocity)];
        head, cabecera tras la rejilla (", shuffle s, flam f"); ticks = [(tick, canal, nota, velocity)]"""
        meta = lambda kind, data: b'\xff' + bytes([kind]) + varlen(len(data)) + data
        step = 96 // per_beat
        ev = [(0, meta(0x03, name.encode())), (0, meta(0x58, bytes([4, 2, 24, 8]))),
              (0, meta(0x01, ('KoniSynth rhythm: %d steps, %d per beat%s' % (steps, per_beat, head)).encode()))]
        ev += [(0, meta(0x01, x.encode())) for x in texts]
        for s, ch, n, v in notes:
            ev += [(s * step, bytes([0x90 | (ch - 1), n, v])), (s * step + step // 2, bytes([0x80 | (ch - 1), n, 0]))]
        for k, ch, n, v in ticks:
            ev += [(k, bytes([0x90 | (ch - 1), n, v])), (k + step // 2, bytes([0x80 | (ch - 1), n, 0]))]
        ev.sort(key=lambda e: (e[0], e[1][0] == 0x90))
        body, now = b'', 0
        for t, e in ev:
            body += varlen(t - now) + e
            now = t
        body += varlen(steps * step - now) + meta(0x2f, b'')
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, 'wb') as f:
            f.write(b'MThd' + struct.pack('>IHHH', 6, 0, 1, 96) + b'MTrk' + struct.pack('>I', len(body)) + body)

    lane = lambda pattern, ch, note: [(i, ch, note, 95) for i, ch_ in enumerate(pattern) if ch_ != '.']
    tmp = os.path.join(RENDERS, 'tr727_rhythms_tmp')
    shutil.rmtree(tmp, ignore_errors=True)
    os.environ['KONISYNTH_RHYTHMS_DIR'] = tmp
    write_midi(os.path.join(tmp, 'TR-727', '01.mid'), 'TR-727 A-1', 16, 4, lane('x...x...x...x...', 10, 60),
               ['KoniSynth accent: ....x...X.......'])
    MEM = KIT + ['--param=drumTempo=120', '--param=drumAccent=1']
    x, fs = render(MEM + ['--param=d727Pattern=1'], 2.0, [], 'tr727_mem.wav', 'Drum Machine')
    peaks = [np.abs(x[int(t * fs):int((t + 0.2) * fs)]).max() for t in (0.0, 0.5, 1.0, 1.5)]
    onsets = [(int(t * fs) + np.flatnonzero(np.abs(x[int(t * fs):int((t + 0.2) * fs)]) > 1e-4)[0]) / fs if p > 0 else -1
              for t, p in zip((0.0, 0.5, 1.0, 1.5), peaks)]
    steps = np.diff(onsets)
    c.check(min(peaks) > 0.01 and np.all(np.abs(steps - 0.5) < 0.002),
            'memoria A-1: 4 golpes cada 500 ms (%s ms)' % ', '.join('%.1f' % (1000 * s) for s in steps))
    db = lambda a, b: 20 * np.log10(a / b)
    weak, strong, again = db(peaks[1], peaks[0]), db(peaks[2], peaks[0]), db(peaks[3], peaks[0])
    # AC = 1: débil 35 / 20 = +4,86 dB; fuerte 56 / 20 = +8,94 dB
    c.check(abs(weak - 4.86) < 0.1 and abs(strong - 8.94) < 0.1 and abs(again) < 0.1,
            'acento débil %+.2f dB (4,86), fuerte %+.2f dB (8,94), sin acento %+.2f dB' % (weak, strong, again))
    e, _ = render(MEM + ['--param=d727Pattern=2'], 1.0, [], 'tr727_mem_empty.wav', 'Drum Machine')
    c.check(np.abs(e).max() == 0.0, 'memoria A-2 vacía: silencio')
    o, _ = render(MEM + ['--param=d727Pattern=0'], 1.0, [], 'tr727_mem_off.wav', 'Drum Machine')
    c.check(np.abs(o).max() == 0.0, 'd727Pattern Off: silencio')
    # Flam (A-3; congas y timbales): en el fichero, adorno (95) en el paso y principal (127) 2 ticks después (UserRhythms.h:27).
    # Cabecera "flam 2" (tecla 11): la principal suena (11 - 0,5) · 2,8 = 29,4 ms después del adorno, con el código del DAC
    # + 3 (23 / 20 = x1,15; firmware, HARDWARE.md §9.9); A-4, el mismo golpe sin flam
    write_midi(os.path.join(tmp, 'TR-727', '03.mid'), 'TR-727 A-3', 16, 4, [], head=', flam 2',
               ticks=[(0, 10, 66, 95), (2, 10, 66, 127)])
    write_midi(os.path.join(tmp, 'TR-727', '04.mid'), 'TR-727 A-4', 16, 4, [(0, 10, 66, 95)], head=', flam 2')
    fl, _ = render(MEM + ['--param=d727Pattern=3'], 0.3, [], 'tr727_mem_flam.wav', 'Drum Machine')
    plain, _ = render(MEM + ['--param=d727Pattern=4'], 0.3, [], 'tr727_mem_noflam.wav', 'Drum Machine')
    first = np.flatnonzero(np.abs(plain) > 1e-4)[0]
    lag = int(round(0.0294 * fs))
    # La principal reinicia el canal (mismo contador, corta al adorno): tras ella, el golpe entero desplazado 29,4 ms y x1,15
    k = first + lag
    tail = fl[k + 64:k + int(0.2 * fs)]
    err = np.abs(tail - 1.15 * plain[first + 64:first + 64 + len(tail)]).max() / np.abs(plain).max()
    c.check(np.abs(fl).max() > 0.01 and err < 0.02 and np.allclose(fl[:k - 64], plain[:k - 64]),
            'flam 2: adorno en el paso y la principal 29,4 ms después, x1,15 (error %.1f %% del pico)' % (100 * err))
    # Tecla 9 (flam 0): sin flam, el paso 'F' suena una vez, igual que el golpe sin flam (bit a bit)
    write_midi(os.path.join(tmp, 'TR-727', '07.mid'), 'TR-727 A-7', 16, 4, [], head=', flam 0',
               ticks=[(0, 10, 66, 95), (2, 10, 66, 127)])
    off, _ = render(MEM + ['--param=d727Pattern=7'], 0.3, [], 'tr727_mem_flam0.wav', 'Drum Machine')
    c.check(np.abs(off).max() > 0.01 and np.array_equal(off, plain), 'flam 0 (tecla 9): el paso suena una vez, igual que sin flam')
    # Shuffle (firmware, 0xE876): el paso impar empieza v pulsos tarde; semicorcheas, 6 pulsos por paso y v = s (s/6 de paso);
    # fusas, 3 pulsos y v = 1, 1, 2, 2 (FF44h). Bongo alto solo en el paso 2 (impar), 120 BPM: semicorchea 125 ms, fusa 62,5 ms
    def onset(pattern, per_beat, s, slot):
        write_midi(os.path.join(tmp, 'TR-727', '%02d.mid' % slot), 'TR-727 A-%d' % slot, 16, per_beat, [(1, 10, 60, 95)],
                   head=', shuffle %d' % s)
        y, _ = render(MEM + ['--param=d727Pattern=%d' % slot], 0.5, [], 'tr727_mem_shuffle%d.wav' % slot, 'Drum Machine')
        return 1000 * np.flatnonzero(np.abs(y) > 1e-4)[0] / fs
    got = [onset(None, 4, 0, 8), onset(None, 4, 3, 9), onset(None, 8, 3, 10), onset(None, 8, 1, 11)]
    want = [125.0, 125.0 + 3 / 6 * 125.0, 62.5 + 2 / 3 * 62.5, 62.5 + 1 / 3 * 62.5]
    got = [a - (got[0] - 125.0) for a in got] # sin el retardo de arranque del golpe (el mismo en los cuatro)
    c.check(all(abs(a - b) < 0.5 for a, b in zip(got, want)),
            'shuffle: paso 2 a %s ms (esperado %s)' % (', '.join('%.1f' % a for a in got), ', '.join('%.1f' % b for b in want)))
    # Cadena y pistas (OM p. 22-29 [L]). A-5 (bongo alto en el paso 1, encadenado) + A-6 (timbal bajo en el paso 1): elegir
    # A-6 toca la cadena entera desde A-5. Pista I = A-1 sin acentos ... aquí A-5 (bongo) y A-6 (timbal): a 120 BPM, un
    # compás de 16 semicorcheas = 2 s
    write_midi(os.path.join(tmp, 'TR-727', '05.mid'), 'TR-727 A-5', 16, 4, [(0, 10, 60, 95)], head=', chained')
    write_midi(os.path.join(tmp, 'TR-727', '06.mid'), 'TR-727 A-6', 16, 4, [(0, 10, 66, 95)])
    bongo, _ = render(MEM, 0.15, ['60:0:0.2:89'], 'tr727_ref_bongo.wav', 'Drum Machine')
    timbale, _ = render(MEM, 0.15, ['66:0:0.2:89'], 'tr727_ref_timbale.wav', 'Drum Machine')

    def which(x, t):
        seg = x[int(t * fs):int(t * fs) + len(bongo)]
        if np.abs(seg).max() < 1e-3:
            return '-'
        err = lambda ref: np.abs(seg[:len(ref)] - ref).max() / np.abs(ref).max()
        return 'BG' if err(bongo) < err(timbale) else 'LTB'

    ch, _ = render(MEM + ['--param=d727Pattern=6'], 4.2, [], 'tr727_chain.wav', 'Drum Machine')
    got = [which(ch, t) for t in (0.0, 2.0, 4.0)]
    c.check(got == ['BG', 'LTB', 'BG'], 'cadena A-5 + A-6 desde A-6: %s (esperado BG, LTB, BG)' % ', '.join(got))
    with open(os.path.join(tmp, 'TR-727', 'tracks.txt'), 'w') as f:
        f.write('Track I: 6 1\nTrack II: 1\n')
    tr, _ = render(MEM + ['--param=d727Track=1'], 7.0, [], 'tr727_track.wav', 'Drum Machine')
    got = [which(tr, t) for t in (0.0, 2.0, 4.0, 6.0)]
    # Compás 1 = A-6 en cadena: A-5 (BG) y A-6 (LTB); compás 2 = A-1 (BG en el paso 1); después, la pista acaba y para (p. 23)
    c.check(got == ['BG', 'LTB', 'BG', '-'] and np.abs(tr[int(6.0 * fs):]).max() == 0.0,
            'pista I (6, 1): %s y silencio al acabar (esperado BG, LTB, BG, -)' % ', '.join(got))
    shutil.rmtree(tmp, ignore_errors=True)

    # Memoria de fábrica (UserRhythms.h Tr727Factory): sin carpeta TR-727, se siembra desde el ROM de programa OS v1.0 si está
    # en la carpeta de ROM (como en la del autor). Los 64 patrones (A-1 ... D-16) y la pista I de 75 compases desde A-1.
    # A-1: Star Chime con acento fuerte en los pasos 1 y 9: a 120 BPM, golpes a 0 y 1 s y nada más en 2 s
    has_program = any(os.path.getsize(os.path.join(real, f)) == 16384 for f in os.listdir(real))
    if has_program:
        os.makedirs(tmp)
        x, fs = render(MEM + ['--param=d727Pattern=1'], 2.0, [], 'tr727_factory_a1.wav', 'Drum Machine')
        files = sorted(f for f in os.listdir(os.path.join(tmp, 'TR-727')) if f.endswith('.mid'))
        c.check(len(files) == 64, 'fábrica: %d patrones escritos (esperado los 64)' % len(files))
        with open(os.path.join(tmp, 'TR-727', 'tracks.txt')) as f:
            track = [l.split(':')[1].split() for l in f if l.startswith('Track I:')][0]
        c.check(len(track) == 75 and track[:3] == ['1', '2', '2'] and track[-1] == '47',
                'fábrica: pista I de %d compases (%s ... %s; esperado 75, 1 2 2 ... 47)' % (len(track), ' '.join(track[:3]), track[-1]))
        env = np.abs(x)
        hits = [t for t in np.arange(0.0, 2.0, 0.125) if env[int(t * fs):int((t + 0.1) * fs)].max() > 1e-3
                and (t == 0.0 or env[int((t - 0.01) * fs):int(t * fs)].max() < env[int(t * fs):int((t + 0.1) * fs)].max() * 0.5)]
        c.check(hits == [0.0, 1.0], 'fábrica A-1: golpes a %s s (esperado 0 y 1)' % ', '.join('%.3f' % t for t in hits))
        shutil.rmtree(tmp, ignore_errors=True)
    else:
        print('  (la carpeta de ROM no tiene el ROM de programa: sin la prueba de la memoria de fábrica)')
else:
    print('  (sin KONI_TR727_ROMS_REAL: solo la prueba sin ROM)')

raise SystemExit(c.summary())
