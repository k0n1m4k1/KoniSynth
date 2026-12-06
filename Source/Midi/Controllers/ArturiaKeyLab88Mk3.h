// Arturia KeyLab 88 mk3 (88 teclas). Fuentes: manual KeyLab mk3 v1.0.4 (Arturia, 30-09-2024; describe los modelos de 49 y
// 61, y es el que enlaza la página de soporte del 88), arturia.com (88 teclas Fatar TP/110 con aftertouch, 9 faders, 9
// encoders y el encoder principal, 12 pads × 4 bancos, hasta 4 pedales) y la reseña de Sound On Sound (pedales Sustain,
// Expression, Aux 1 y Aux 2; aftertouch de canal en el teclado).
// Programas: Arturia (Analog Lab), DAW (superficie de control) y User. Solo en un User Program están documentados los CC
// por defecto (manual, "Default Values for Encoders / Faders"): encoders 74/71/76/77/93/18/19/16/17, faders
// 73/75/79/72/80/81/82/83/85; pads, notas 36-47 en el canal 10 (banco A).
// MIDI Learn interpreta el valor como absoluto (valor / 127, Midi/MidiLearn.h): los encoders deben ir en modo Absolute.
// Sin verificar con el aparato: modo de fábrica de los encoders, canal por defecto, nombres de los puertos USB, CC de los
// pedales y si el aftertouch de los pads es de canal o polifónico.
// Mapa por defecto: siguiendo los CC de fábrica del User Program, el encoder 1 (CC 74, brillo) al corte y el 2 (CC 71) a la
// resonancia; los faders 1-4 a la envolvente A/D/S/R (el fader 1 manda CC 73, Attack Time, y el 4 CC 72, Release Time,
// en la lista de controladores de sonido de MIDI 1.0; los CC 75 y 79 de los faders 2 y 3 no se han verificado).
#pragma once

static const ControllerProfile& arturiaKeyLab88Mk3()
{
    using K = ControllerControl::Kind;
    static const ControllerProfile profile {
        "Arturia KeyLab 88 mk3",
        {
            { "Encoder 1", K::encoder, "cutoff" },    { "Encoder 2", K::encoder, "resonance" },
            { "Encoder 3", K::encoder, "filterEnv" }, { "Encoder 4", K::encoder, "lfoRate" },
            { "Encoder 5", K::encoder, "glide" },     { "Encoder 6", K::encoder, "macro1" },
            { "Encoder 7", K::encoder, "macro2" },    { "Encoder 8", K::encoder, "macro3" },
            { "Encoder 9", K::encoder, "macro4" },
            { "Fader 1", K::fader, "attack" },        { "Fader 2", K::fader, "decay" },
            { "Fader 3", K::fader, "sustain" },       { "Fader 4", K::fader, "release" },
            { "Fader 5", K::fader, "osc1Level" },     { "Fader 6", K::fader, "osc2Level" },
            { "Fader 7", K::fader, "subLevel" },      { "Fader 8", K::fader, "echoMix" },
            { "Fader 9", K::fader, "ambientMix" },
            { "Main encoder", K::encoder, nullptr },  { "Pads 1-12, banks A-D (channel 10)", K::pad, nullptr },
            { "Pitch wheel", K::wheel, nullptr },     { "Mod wheel (CC 1)", K::wheel, nullptr },
            { "Sustain / Expression / Aux 1 / Aux 2 pedals", K::pedal, nullptr },
        },
        "Load a User Program (Prog button): the Arturia and DAW programs control Analog Lab or the DAW (in Logic Pro, its "
        "control surface). Set the encoders to Absolute in Settings > Encoders (relative ones are not read; the first turn "
        "after power-on jumps from 0). Pads: GM drum notes 36-47 on channel 10. Set Macros 1-4 in the Macros dialog."
    };
    return profile;
}
