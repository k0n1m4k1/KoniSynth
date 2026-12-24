# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Legato del secuenciador (Midi/StepSequencer.h, seqLegato): cada nota dura hasta la siguiente y el Synth la toca en legato
# aunque su modo de voces sea Poly. Con un ataque de 60 ms, un ataque nuevo se ve como un hueco de nivel al empezar el paso
import numpy as np
from common import Checker, render

c = Checker('secuenciador')
STEP = 0.5  # 1/4 a 120 BPM
BASE = ['--param=voiceMode=0', '--param=attack=0.06', '--param=sustain=1', '--param=release=0.005', '--param=drift=0',
        '--param=cutoff=20000', '--param=seqOn=1', '--param=seqRate=0', '--param=seqLength=4', '--param=arpBpm=120', '--param=seqGate=0.5']
LEGATO = '--param=seqLegato=1'
MELODY = ['--param=stepNote1=0', '--param=stepNote2=4', '--param=stepNote3=7', '--param=stepNote4=12']


def play(*extra):
    return render(BASE + MELODY + list(extra), 2.2, ['57:0.0:2.1:100'], 'sequencer.wav')


def level(x, fs, start, seconds):
    part = x[int(start * fs):int((start + seconds) * fs)]
    return np.sqrt(np.mean(part * part)) + 1e-12


def attack_dip(x, fs, step):
    """Nivel de los primeros 15 ms del paso frente al de su centro, en dB."""
    start = step * STEP + 0.005
    return 20 * np.log10(level(x, fs, start, 0.015) / level(x, fs, start + 0.1, 0.1))


def gate_gap(x, fs, step):
    """Nivel del último cuarto del paso frente al de su centro, en dB."""
    return 20 * np.log10(level(x, fs, (step + 0.8) * STEP, 0.05) / level(x, fs, (step + 0.25) * STEP, 0.05))


off, fs = play()
c.check(attack_dip(off, fs, 1) < -6 and gate_gap(off, fs, 1) < -40,
        'apagado: cada paso ataca (%.1f dB) y Gate lo corta (%.1f dB)' % (attack_dip(off, fs, 1), gate_gap(off, fs, 1)))

on, fs = play(LEGATO)
dips = [attack_dip(on, fs, k) for k in (1, 2, 3)]
gaps = [gate_gap(on, fs, k) for k in (0, 1, 2)]
c.check(min(dips) > -3 and min(gaps) > -3,
        'encendido, en Poly: sin ataque nuevo (%.1f dB) ni hueco (%.1f dB)' % (min(dips), min(gaps)))

repeated, fs = play(LEGATO, '--param=stepNote2=0')
c.check(attack_dip(repeated, fs, 1) < -6 and gate_gap(repeated, fs, 0) < -40 and gate_gap(repeated, fs, 1) > -3,
        'nota repetida: Gate la corta (%.1f dB) y vuelve a atacar (%.1f dB); la siguiente, distinta, ligada'
        % (gate_gap(repeated, fs, 0), attack_dip(repeated, fs, 1)))

tied, fs = play(LEGATO, '--param=stepNote2=0', '--param=stepTie1=1')
c.check(attack_dip(tied, fs, 1) > -3, 'nota repetida con Tie: se prolonga (%.1f dB)' % attack_dip(tied, fs, 1))

rest, fs = play(LEGATO, '--param=stepOn2=0')
silence = 20 * np.log10(level(rest, fs, 1.4 * STEP, 0.1) / level(rest, fs, 0.4 * STEP, 0.1))
c.check(silence < -40, 'un silencio corta la nota (%.1f dB)' % silence)


def fundamentals(x, fs, step, notes):
    """Notas (MIDI) cuyo fundamental está a menos de 20 dB del más fuerte en el centro del paso."""
    part = x[int((step + 0.4) * STEP * fs):int((step + 0.8) * STEP * fs)]
    spectrum = np.abs(np.fft.rfft(part * np.hanning(len(part)), 1 << 17))
    peaks = {n: spectrum[int(round(440 * 2 ** ((n - 69) / 12) * (1 << 17) / fs)) + np.arange(-6, 7)].max() for n in notes}
    return [n for n in notes if peaks[n] > max(peaks.values()) / 10]


chord, fs = play(LEGATO, '--param=chordOn=1', '--param=chordType=3')
heard = fundamentals(chord, fs, 0, (57, 61, 64))
c.check(heard == [57, 61, 64], 'con Chord Memory, cada paso sigue siendo un acorde: %s' % heard)
raise SystemExit(c.summary())
