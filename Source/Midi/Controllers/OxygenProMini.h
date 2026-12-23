// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// M-Audio Oxygen Pro Mini (32 teclas). Disposición según el manual de usuario v1.2: 4 knobs absolutos, 1 encoder,
// 4 faders, ruedas de pitch y modulación (CC 1), entrada de pedal, 8 pads × 2 bancos; sin aftertouch. Puertos USB: 1 =
// notas y preset, 3 = Mackie, 4 = editor. La tabla de CC por defecto no está publicada; hay indicios de que los knobs
// mandan CC 120-127 (mensajes de modo de canal), que KoniSynth no puede asignar: el asistente avisa y hay que cambiarlos
// en el Preset Editor del Oxygen. Mapa por defecto (2026-12-13): solo controles comunes a todos los motores. Knobs -> Macros
// 1-4, faders -> Macros 5-8, botones -> Record, Stop, Play y PANIC; pads -> notas (Drum Machine, mapa GM). El encoder no se
// asigna (su modo, relativo o absoluto, no está verificado; MIDI Learn lee valores absolutos): sin tempo ni Gain.
#pragma once

static const ControllerProfile& oxygenProMini()
{
    using K = ControllerControl::Kind;
    static const ControllerProfile profile {
        "M-Audio Oxygen Pro Mini",
        {
            { "Knob 1", K::knob, "macro1" },     { "Knob 2", K::knob, "macro2" },
            { "Knob 3", K::knob, "macro3" },     { "Knob 4", K::knob, "macro4" },
            { "Fader 1", K::fader, "macro5" },   { "Fader 2", K::fader, "macro6" },
            { "Fader 3", K::fader, "macro7" },   { "Fader 4", K::fader, "macro8" },
            { "Button (Record)", K::pad, "action:record" },  { "Button (Stop)", K::pad, "action:stop" },
            { "Button (Play)", K::pad, "action:play" },      { "Button (PANIC)", K::pad, "action:panic" },
            { "Encoder", K::encoder, nullptr },  { "Pads 1-8 (A/B)", K::pad, nullptr },
            { "Pitch wheel", K::wheel, nullptr }, { "Mod wheel (CC 1)", K::wheel, nullptr }, { "Pedal", K::pedal, nullptr },
        },
        "Use MIDI port 1 (notes). If a knob sends CC 120-127 (channel mode messages, e.g. All Notes Off), KoniSynth can't "
        "learn it: change that knob to a CC between 0 and 119 in the Oxygen Preset Editor. Pads play notes (Drum Machine: "
        "General MIDI drum map). Mod wheel already controls vibrato (Mod Wheel depth). Give the 8 macros their targets in the "
        "Macros dialog. Buttons: any that sends a CC; press Skip for those that don't."
    };
    return profile;
}
