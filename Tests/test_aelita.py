# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Aelita dentro del plugin (Engines/AelitaEngine.h y Params/AelitaParams.h). El modelo del circuito lo prueba aelitatest
# (KoniBench). Aquí, lo que depende del plugin: que cada mando llegue al motor, la prioridad de notas, el modo Poly, la
# rueda de tono, la afinación, la velocidad y el pedal de sostenido, que el aparato no tiene.
import sys

from common import Checker
from device_engine import DeviceEngine, cents_from, check_controls, check_keyboard, check_poly, second_half

c = Checker('Aelita')
CENTS_TOLERANCE = 3.0
aelita = DeviceEngine('Aelita', 'aelita.wav')

# Afinación, en el registro de 8'
for note in (41, 60, 84):
    error = cents_from(aelita.held(note), note)
    c.check(abs(error) < CENTS_TOLERANCE, 'nota %d afinada: %+.1f cents' % (note, error))

# Cada mando cambia el sonido. Los que dependen de otro llevan el suyo puesto
CONTROLS = {
    'aeTune=2': (), 'aeTune1=2': (), 'aeReg1=1': (), 'aeWave1=2': (), 'aeVol1=5': (), 'aeCutoff=6': (),
    'aeRes=8': ('aeCutoff=5',),
    'aeOn2=1': ('aeVol2=8', 'aeWave2=2'), 'aeOn3=1': ('aeVol3=8', 'aeWave3=1'), 'aeMod13=1': (), 'aeUnison=1': (),
    'aeVol16=8': ('aeUnison=1',), 'aeStrings=1': ('aeOn2=1', 'aeVol2=8'), 'aeVib1=1': ('aeVibDepth=8', 'aeLfoRate=7'),
    'aeVibDepth=8': ('aeVib1=1', 'aeLfoRate=7'), 'aeLfoRate=9': ('aeVib1=1', 'aeVibDepth=8'),
    'aeLfoWave=1': ('aeVib1=1', 'aeVibDepth=8', 'aeLfoRate=7'),
    'aeTremolo=1': ('aeTremDepth=9', 'aeLfoRate=7', 'aeCutoff=5'),
    'aeTremDepth=9': ('aeTremolo=1', 'aeLfoRate=7', 'aeCutoff=5'), 'aeEnvDepth=8': ('aeCutoff=8',),
    'aeKbd1=1': ('aeCutoff=7',), 'aeKbd2=1': ('aeCutoff=7',), 'aeFAttack=6': ('aeCutoff=8', 'aeEnvDepth=8'),
    'aeFDecay=5': ('aeCutoff=8', 'aeEnvDepth=8', 'aeFLevel=2'), 'aeFLevel=2': ('aeCutoff=8', 'aeEnvDepth=8'),
    'aeAttack=6': (), 'aeDecay=6': ('aeLevel=3',), 'aeLevel=4': (), 'aeShortDecay=0': ('aeDecay=6',), 'aePedal=0.4': (),
    'aeDrift=1': (),
}
check_controls(c, aelita, CONTROLS)

# Como el aparato: una nota, la más aguda
both = aelita.play(['60:0:1:100', '67:0.02:0.9:100'])
c.check(abs(cents_from(second_half(both), 67)) < CENTS_TOLERANCE, 'mono: suena la tecla más aguda')
check_keyboard(c, aelita)
check_poly(c, aelita, 'aePoly=1', CENTS_TOLERANCE)
sys.exit(c.summary())
