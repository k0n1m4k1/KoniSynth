// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Reparto de un bloque de audio entre sus mensajes MIDI, para los motores que atienden cada mensaje en su muestra. La
// incluye KoniSynth.cpp antes de los motores que la usan. No es una cabecera independiente.
#pragma once

// renderRange (inicio, fin): calcula esas muestras. handle (mensaje): nota, controlador... Los SysEx se saltan:
// construirlos reservaría memoria en el hilo de audio
template <typename RenderRange, typename Handle>
void splitAtEvents (const juce::MidiBuffer& midi, int numSamples, RenderRange&& renderRange, Handle&& handle)
{
    constexpr int longestChannelMessage = 3; // bytes
    auto position = 0;
    for (const auto metadata : midi)
    {
        const auto eventPosition = juce::jlimit (position, numSamples, metadata.samplePosition);
        renderRange (position, eventPosition);
        position = eventPosition;
        if (metadata.numBytes <= longestChannelMessage)
            handle (metadata.getMessage());
    }
    renderRange (position, numSamples);
}
