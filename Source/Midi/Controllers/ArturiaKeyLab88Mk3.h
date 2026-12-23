// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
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
// Mapa por defecto (2026-12-13): solo controles comunes a todos los motores. Encoders 1-8 -> Macros 1-8, encoder 9 -> tempo,
// fader 9 -> Gain; botones -> Record, Stop, Play y PANIC (los botones de transporte y los pads mandan CC solo si el User
// Program los configura así: sin verificar con el aparato; si no mandan CC, Skip). Los faders 1-8 quedan libres.
#pragma once

static const ControllerProfile& arturiaKeyLab88Mk3()
{
    using K = ControllerControl::Kind;
    static const ControllerProfile profile {
        "Arturia KeyLab 88 mk3",
        {
            { "Encoder 1", K::encoder, "macro1" },    { "Encoder 2", K::encoder, "macro2" },
            { "Encoder 3", K::encoder, "macro3" },    { "Encoder 4", K::encoder, "macro4" },
            { "Encoder 5", K::encoder, "macro5" },    { "Encoder 6", K::encoder, "macro6" },
            { "Encoder 7", K::encoder, "macro7" },    { "Encoder 8", K::encoder, "macro8" },
            { "Encoder 9", K::encoder, "tempo" },     { "Fader 9", K::fader, "outputGain" },
            { "Button (Record)", K::pad, "action:record" },  { "Button (Stop)", K::pad, "action:stop" },
            { "Button (Play)", K::pad, "action:play" },      { "Button (PANIC)", K::pad, "action:panic" },
            { "Faders 1-8", K::fader, nullptr },
            { "Main encoder", K::encoder, nullptr },  { "Pads 1-12, banks A-D (channel 10)", K::pad, nullptr },
            { "Pitch wheel", K::wheel, nullptr },     { "Mod wheel (CC 1)", K::wheel, nullptr },
            { "Sustain / Expression / Aux 1 / Aux 2 pedals", K::pedal, nullptr },
        },
        "Load a User Program (Prog button): the Arturia and DAW programs control Analog Lab or the DAW (in Logic Pro, its "
        "control surface). Set the encoders to Absolute in Settings > Encoders (relative ones are not read; the first turn "
        "after power-on jumps from 0). Pads: GM drum notes 36-47 on channel 10. Give the 8 macros their targets in the Macros dialog. Buttons: any that sends a CC "
        "(set it in the User Program); press Skip for those that don't."
    };
    return profile;
}
