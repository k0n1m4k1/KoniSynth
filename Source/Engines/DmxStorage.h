// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// La memoria de la DMX en disco. Se incluye desde KoniSynth.cpp, detrás de UserRhythms.h (carpeta de ritmos)
#pragma once

#include "DmxFactory.h"

//==============================================================================
// La memoria hace las veces de la que guarda la batería del aparato: es de la máquina, no del proyecto, como las de los
// demás kits. Las «cintas» son ficheros iguales en la carpeta que elija el usuario
namespace DmxSeq
{
inline juce::File storageFolder() { return UserRhythms::rootFolder().getChildFile ("DMX"); }
inline juce::File memoryFile() { return storageFolder().getChildFile ("memory.txt"); }

inline std::optional<Memory> readMemory (const juce::File& file)
{
    constexpr juce::int64 maxBytes = 1 << 20; // una memoria llena ocupa unos 40 KB
    if (! file.existsAsFile() || file.getSize() > maxBytes)
        return {};
    return Memory::fromText (file.loadFileAsString());
}

// Escritura atómica: otra instancia nunca lee un fichero a medias
inline bool writeMemory (const juce::File& file, const Memory& memory)
{
    if (! file.getParentDirectory().createDirectory())
        return false;
    juce::TemporaryFile temporary (file);
    return temporary.getFile().replaceWithText (memory.toText()) && temporary.overwriteTargetFileWithTemporary();
}

// La memoria guardada o, si aún no hay ninguna, la de fábrica. Un fichero estropeado se aparta: no se escribe encima
inline Memory loadMachineMemory()
{
    const auto file = memoryFile();
    if (auto saved = readMemory (file))
        return *std::move (saved);
    if (file.existsAsFile())
        file.moveFileTo (storageFolder().getNonexistentChildFile ("memory (damaged)", ".txt"));
    return factoryMemory();
}
} // namespace DmxSeq
