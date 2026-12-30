# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Alisa 1377 y 1387 dentro del plugin (Engines/AlisaEngine.h y Params/AlisaParams.h). El modelo del circuito lo prueba
# alisatest (KoniBench). Aquí, lo que depende del plugin: que cada mando llegue al motor en su modelo, la prioridad de
# notas, el modo Poly, la rueda de modulación, la afinación, la velocidad y el pedal, que los aparatos no tienen.
import sys

import numpy as np

from common import Checker
from device_engine import DeviceEngine, cents_from, check_controls, check_keyboard, check_poly, differs, second_half

c = Checker('Alisa')
CENTS_TOLERANCE = 5.0
NO_DRIFT = 'alDrift=0'
alisa_1377 = DeviceEngine('Alisa', 'alisa.wav', ['alModel=0', NO_DRIFT])
alisa_1387 = DeviceEngine('Alisa', 'alisa.wav', ['alModel=1', NO_DRIFT])

# Mandos que tienen los dos modelos
SHARED_CONTROLS = {
    'alTune=0.5': (), 'alTri=1': (), 'alPulse=1': (), 'alSaw=0': ('alPulse=1',), 'alWidth=5': ('alPulse=1',),
    'alCutoff=8': (), 'alReso=6': (), 'alAAttack=6': (), 'alLevel=4': (), 'alOutOn=0': (),
}
LFO_1377 = ('alLfoOn=1', 'alLfoRate=8')
CONTROLS_1377 = {
    'alOctUp2=0': (), 'alOctUp1=1': ('alOctUp2=0',), 'alHarmOn=1': (), 'alHarmonics=8': ('alHarmOn=1',),
    'alFm=6': LFO_1377, 'alPwm=8': LFO_1377 + ('alPulse=1',), 'alFiltLfo=8': LFO_1377,
    'alLfoOn=1': ('alFm=6', 'alLfoRate=8'), 'alLfoRate=9': ('alLfoOn=1', 'alFm=6'),
    'alLfoFast=1': LFO_1377 + ('alFm=6',), 'alLfoWave=1': LFO_1377 + ('alFm=6',),
    'alFiltEnvOn=1': (), 'alFAttack=6': ('alFiltEnvOn=1',),
    'alFDecay=5': ('alFiltEnvOn=1',), 'alFSustain=6': ('alFiltEnvOn=1',), 'alASustain=4': (),
    'alADecay=6': ('alASustain=2',),
}
LFO_1387 = ('alPulse=1', 'alPwm=8')
SECOND = ('alFiltEnvOn=1', 'alMix2=8')
CONTROLS_1387 = {
    'alMix1=4': (), 'alMix2=8': ('alFiltEnvOn=1',), 'alNoise=8': ('alFiltEnvOn=1',), 'alInterval=5': SECOND,
    'alWave2=1': SECOND, 'alSync=1': SECOND + ('alInterval=5',), 'alSub=1': (), 'alReg32=1': (), 'alReg16=1': (),
    'alReg8=0': ('alReg16=1',), 'alPwm=8': ('alPulse=1', 'alLfoRate=7'), 'alLfoRate=9': LFO_1387,
    'alLfoWave=1': LFO_1387, 'alTrack=9': (), 'alFiltEnvOn=1': ('alFiltEnvAmt=8', 'alFDecay=6'),
    'alFiltEnvAmt=8': ('alFiltEnvOn=1', 'alFDecay=6'), 'alFAttack=6': ('alFiltEnvOn=1', 'alFiltEnvAmt=8', 'alFDecay=6'),
    'alFDecay=6': ('alFiltEnvOn=1', 'alFiltEnvAmt=8'), 'alSustainOn=0': (), 'alADecay=6': ('alSustainOn=0',),
}


def check_tuning(device, label):
    for note in (41, 60, 76):
        error = cents_from(device.held(note), note)
        c.check(abs(error) < CENTS_TOLERANCE, 'nota %d afinada: %+.1f cents%s' % (note, error, label))


def check_priority(device, sounding, label):
    """Con dos teclas pulsadas, sounding es la que suena."""
    both = device.play(['60:0:1:100', '67:0.02:0.95:100'])
    error = abs(cents_from(second_half(both), sounding))
    c.check(error < CENTS_TOLERANCE, 'mono: suena la nota %d de 60 y 67%s' % (sounding, label))


def check_release(device, label):
    """El final solo se nota tras soltar. En la 1377 no dura más que la caída."""
    notes = ['60:0:0.3:100']
    short = device.play(notes, 'alADecay=9')
    long = device.play(notes, 'alADecay=9', 'alARelease=6')
    c.check(differs(short, long), 'actúa alARelease=6' + label)


def check_filter_release():
    parameters = ('alFiltEnvOn=1', 'alFSustain=8', 'alFDecay=9', 'alADecay=9', 'alARelease=9')
    notes = ['60:0:0.3:100']
    short = alisa_1377.play(notes, *parameters)
    long = alisa_1377.play(notes, *parameters, 'alFRelease=7')
    c.check(differs(short, long), 'actúa alFRelease=7 en la 1377')


def check_portamento(device, needed, label):
    notes = ['48:0:0.4:100', '72:0.4:0.5:100']
    without = device.play(notes, *needed)
    with_it = device.play(notes, *needed, 'alPortaTime=8')
    c.check(differs(without, with_it), 'actúa alPortaTime=8' + label)


def check_wheel():
    """La rueda de modulación lleva el LFO a los generadores o, por el mando Vibration, al filtro."""
    wheel_up = ['cc:0:1:127:1', '60:0.05:0.9:100']
    wheel_down = ['cc:0:1:0:1', '60:0.05:0.9:100']
    for destination in ('alModDest=0', 'alModDest=1'):
        parameters = ('alLfoRate=7', 'alFiltLfo=8', destination)
        moved = differs(alisa_1387.play(wheel_up, *parameters), alisa_1387.play(wheel_down, *parameters))
        c.check(moved, 'la rueda modula con %s en la 1387' % destination)
    unmoved = np.array_equal(alisa_1377.play(wheel_up), alisa_1377.play(wheel_down))
    c.check(unmoved, 'la rueda no hace nada en la 1377')


for device, controls, sounding, label in ((alisa_1377, CONTROLS_1377, 60, ' en la 1377'),
                                          (alisa_1387, CONTROLS_1387, 67, ' en la 1387')):
    check_tuning(device, label)
    check_controls(c, device, SHARED_CONTROLS, label)
    check_controls(c, device, controls, label)
    check_release(device, label)
    check_priority(device, sounding, label)
    check_keyboard(c, device, label)
    check_poly(c, device, 'alPoly=1', CENTS_TOLERANCE, label)

check_filter_release()
check_portamento(alisa_1377, (), ' en la 1377')
check_portamento(alisa_1387, ('alPortaOn=1',), ' en la 1387')
check_wheel()
drifting = DeviceEngine('Alisa', 'alisa.wav')
with_drift = drifting.play(['60:0:1:100'], 'alDrift=10')
without_drift = drifting.play(['60:0:1:100'], NO_DRIFT)
c.check(differs(with_drift, without_drift), 'actúa alDrift=10')
chord = ['60:0:1:100', '64:0:1:100', '67:0:1:100']
c.check(differs(alisa_1377.play(chord, 'alPoly=1', 'alVoices=2'), alisa_1377.play(chord, 'alPoly=1', 'alVoices=4')),
        'actúa alVoices=2')
sys.exit(c.summary())
