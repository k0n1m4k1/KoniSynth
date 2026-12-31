cmake_minimum_required(VERSION 3.22)

# macOS (sin compilar ni probar todavía: ver docs/BUILDING-macos.md). Solo cuando CMake corre en un Mac (CMAKE_HOST_APPLE
# existe antes de project(); APPLE, no) y antes de project(), que es donde CMake fija el destino: en Windows y Linux este
# bloque no hace nada.
# - Versión mínima de macOS: 11.0, la primera de Apple Silicon (JUCE 9.0.4, README.md: "Apple Silicon macOS 11.0"; su
#   destino mínimo es 10.11). Sin fijarla, CMake usa la del SDK instalado y el binario solo arranca en ese macOS o posterior.
#   Además, clap-juce-extensions compara la variable sin comprobar que tenga valor (cmake/ClapTargetHelpers.cmake:123).
#   Se cambia con -DCMAKE_OSX_DEPLOYMENT_TARGET=<versión> (un valor dado con -D no se pisa: set(CACHE) sin FORCE).
# - Arquitectura: por defecto la del equipo (arm64 en Apple Silicon). KONISYNTH_MACOS_UNIVERSAL=ON equivale a
#   -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" (JUCE, docs/CMake API.md, "Building universal binaries for macOS"); solo en
#   una carpeta de build nueva (no se cambia la arquitectura de una ya configurada).
if(CMAKE_HOST_APPLE)
    option(KONISYNTH_MACOS_UNIVERSAL "macOS: build universal binaries (arm64 + x86_64) instead of the host architecture" OFF)
    if(KONISYNTH_MACOS_UNIVERSAL AND NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS target architectures" FORCE)
    endif()
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version the binaries run on")
endif()

project(KoniSynth VERSION 1.4.0) # numérica (VST3/CLAP/AU); la visible es KONI_VERSION_LABEL

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Runtime de C++ estático (/MT): los binarios no dependen de MSVCP140/VCRUNTIME140 (sin Redistributable en el
# equipo de destino). Antes de FetchContent para que JUCE use el mismo runtime.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
# MSVC: /Gy (una sección COMDAT por función) en todo, también en JUCE y dependencias: sin ella el enlazador descarta el
# LTCG incremental de KONISYNTH_FAST_LINK ("Not all modules are compiled with -Gy"). Antes de FetchContent para que les alcance
if(MSVC)
    add_compile_options($<$<CONFIG:Release>:/Gy>)
endif()

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        9.0.4
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(KoniSynth
    COMPANY_NAME             "KoniSynth"
    PRODUCT_NAME             "KoniSynth"
    PLUGIN_MANUFACTURER_CODE Koni
    PLUGIN_CODE              Ksyn
    IS_SYNTH                 TRUE
    NEEDS_MIDI_INPUT         TRUE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    COPY_PLUGIN_AFTER_BUILD  FALSE
    ICON_BIG                 Resources/KoniSynth-512.png # icono del ejecutable (JUCE genera el .ico; original: KoniSynth.png)
    # macOS: el bus de entrada (vocoder, monitor, Polivoks) está activo por defecto y el standalone abre el dispositivo de
    # entrada. Apple exige NSMicrophoneUsageDescription en el Info.plist de toda app que use el micrófono, desde macOS 10.14
    # (developer.apple.com/documentation/bundleresources/information-property-list/nsmicrophoneusagedescription); qué pasa
    # sin ella (entrada muda o cierre de la app) no está verificado. Solo cambia el Info.plist de los bundles de Apple
    # (JUCE, docs/CMake API.md, MICROPHONE_PERMISSION_ENABLED; juce_PlistOptions.cpp:146)
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "KoniSynth uses the audio input for its vocoder, the input monitor and the Polivoks external input."
    # AU (Audio Unit v2, para Logic Pro y GarageBand): JUCE solo lo activa al compilar en macOS
    # (JUCEModuleSupport.cmake:278, _juce_get_platform_plugin_kinds); en Windows y Linux la lista queda como estaba.
    # Con IS_SYNTH TRUE el tipo es kAudioUnitType_MusicDevice, 'aumu' (JUCEUtils.cmake:1903): auval -v aumu Ksyn Koni.
    # Los códigos Koni / Ksyn cumplen lo que pide JUCE para AU y GarageBand 10.3 (docs/CMake API.md: primera letra
    # mayúscula y el resto minúsculas). No cambiarlos: identifican al plugin en los proyectos guardados
    FORMATS                  VST3 AU Standalone)

target_sources(KoniSynth PRIVATE Source/KoniSynth.cpp Source/SimdAvx2.cpp
    Source/WinMaximiseFix.cpp # Windows: ventana maximizada con la barra de tareas a la izquierda o arriba (en otros sistemas, vacío)
    Source/TouchpadReader.cpp # toques de un panel táctil por Raw Input (Windows)
    Source/TouchpadReaderLinux.cpp # y por evdev (en los demás sistemas, vacío)
    Source/ThirdParty/NukedOPLL/opll.c # Nuked-OPLL, GPL-2.0+ (YM2413 / VRC7)
    Source/ThirdParty/TDA8425_emu/TDA8425_emu.c Source/ThirdParty/YM7128B_emu/YM7128B_emu.c # AdLib Gold (A. Zoppi, BSD-2-Clause)
    Source/ThirdParty/MTS-ESP/libMTSClient.cpp # cliente MTS-ESP (ODDSound), 0BSD: carga LIBMTS.dll solo si está instalada
    # Emulador del M-VAVE FM-1 (motor 16; port de fm1-emu, MIT): unidades propias, como en KoniFm1Tests y KoniFm1Run
    Source/Fm1/Fm1Isa.cpp Source/Fm1/Fm1Cpu.cpp Source/Fm1/Fm1Fwsc.cpp Source/Fm1/Fm1Devices.cpp Source/Fm1/Fm1Periph.cpp
    Source/Fm1/Fm1Soc.cpp Source/Fm1/Fm1Hle.cpp Source/Fm1/Fm1Jit.cpp)
# la tabla de la ISA (Fm1IsaTable.inc, 3,2 MB) necesita /bigobj; los comentarios en español, /utf-8
set_source_files_properties(Source/Fm1/Fm1Isa.cpp Source/Fm1/Fm1Cpu.cpp Source/Fm1/Fm1Fwsc.cpp Source/Fm1/Fm1Devices.cpp
    Source/Fm1/Fm1Periph.cpp Source/Fm1/Fm1Soc.cpp Source/Fm1/Fm1Hle.cpp Source/Fm1/Fm1Jit.cpp PROPERTIES COMPILE_OPTIONS "$<$<CXX_COMPILER_ID:MSVC>:/utf-8;/bigobj>")
# Código de terceros sin modificar: sin avisos (los suyos no son de KoniSynth)
set_source_files_properties(Source/ThirdParty/NukedOPLL/opll.c Source/ThirdParty/TDA8425_emu/TDA8425_emu.c
    Source/ThirdParty/YM7128B_emu/YM7128B_emu.c PROPERTIES COMPILE_OPTIONS "$<$<C_COMPILER_ID:MSVC>:/w>")
set_source_files_properties(Source/ThirdParty/MTS-ESP/libMTSClient.cpp PROPERTIES COMPILE_OPTIONS "$<$<CXX_COMPILER_ID:MSVC>:/w>")
# Munt mt32emu 2.8.3 (Roland MT-32 / CM-32L, LGPL-2.1+): biblioteca estática sin modificar (config.h generado a mano). Las ROM
# de Roland no se incluyen: las aporta el usuario
file(GLOB MT32EMU_SOURCES Source/ThirdParty/mt32emu/src/*.cpp Source/ThirdParty/mt32emu/src/sha1/*.cpp
    Source/ThirdParty/mt32emu/src/srchelper/*.cpp Source/ThirdParty/mt32emu/src/srchelper/srctools/src/*.cpp)
add_library(mt32emu STATIC ${MT32EMU_SOURCES})
target_compile_definitions(mt32emu PUBLIC MT32EMU_WITH_INTERNAL_RESAMPLER)
target_include_directories(mt32emu PUBLIC Source/ThirdParty/mt32emu/src)
target_compile_options(mt32emu PRIVATE "$<$<CXX_COMPILER_ID:MSVC>:/w>")
set_target_properties(mt32emu PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(KoniSynth PRIVATE mt32emu)
# Motores, DSP, efectos, MIDI, parámetros, presets e interfaz: cabeceras incluidas desde KoniSynth.cpp (listadas para el IDE)
file(GLOB KONI_HEADERS CONFIGURE_DEPENDS Source/Engines/*.h Source/Dsp/*.h Source/Effects/*.h Source/Midi/*.h Source/Params/*.h Source/Presets/*.h Source/UI/*.h Source/Midi/Controllers/*.h Source/Import/*.h Source/Settings/*.h)
target_sources(KoniSynth PRIVATE ${KONI_HEADERS})

# CLAP (experimental): JUCE 9.0.4 no lo trae de serie (tampoco la rama develop, 2026-10-20); clap-juce-extensions
# (MIT, free-audio) lo añade como formato extra. Fijado a un commit (main de 2026-10-06) para builds reproducibles.
# clap-validator 0.4.1 (2026-12-06): 33 de 44 pruebas pasan, 0 fallos, 1 aviso (state-invalid-random) y 10 omitidas.
option(KONISYNTH_CLAP "Build the CLAP format with clap-juce-extensions" ON)
if(KONISYNTH_CLAP)
    FetchContent_Declare(clap_juce_extensions
        GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
        GIT_TAG        7adee3a1bd4684d4caa5601100e364abccff4b4d
        GIT_SUBMODULES_RECURSE TRUE)
    FetchContent_MakeAvailable(clap_juce_extensions)
    clap_juce_extensions_plugin(TARGET KoniSynth
        CLAP_ID "com.konisynth.konisynth"
        CLAP_FEATURES instrument synthesizer stereo)
    # Windows: los datos de versión (ProductName, ProductVersion, FileVersion) del .rc que JUCE genera y enlaza al VST3 y
    # al Standalone (KoniSynth_rc_lib, JUCEUtils.cmake _juce_add_resources_rc); clap-juce-extensions no lo enlaza y el
    # .clap salía sin ellos (SignPath comprueba que coincidan en todos los binarios)
    if(WIN32 AND TARGET KoniSynth_rc_lib)
        target_link_libraries(KoniSynth_CLAP PRIVATE KoniSynth_rc_lib)
    endif()
endif()

# Solo desarrollo (MSVC): LTCG incremental. JUCE enlaza con /LTCG completo y cada formato repite toda la generación de
# código (≈ 57 s por formato). Con /LTCG:INCREMENTAL el enlazador guarda .iobj/.ipdb y solo regenera las funciones que
# cambian. Medido (cambio en Displays.h, VST3 + Standalone, /m:1 CL_MPCount=6): 130 s → 34 s, renders de regresión
# idénticos, pero +18-23 % de CPU en los escenarios pesados de KoniBench. Apagado por defecto: las
# releases y las medidas de CPU se hacen con el LTCG completo
option(KONISYNTH_FAST_LINK "Incremental LTCG for faster development rebuilds (slower binaries; never for releases)" OFF)
if(MSVC AND KONISYNTH_FAST_LINK)
    foreach(t KoniSynth_VST3 KoniSynth_Standalone KoniSynth_CLAP)
        if(TARGET ${t})
            target_link_options(${t} PRIVATE $<$<CONFIG:Release>:/LTCG:INCREMENTAL>)
        endif()
    endforeach()
endif()

# Ruta AVX2: solo este fichero se compila con AVX2 y sin LTCG (/GL-), para que ningún código AVX2 se inline ni se
# comparta con el resto; el plugin elige la ruta en tiempo de ejecución (CPU + autoprueba + casilla en Settings).
if(MSVC)
    set_source_files_properties(Source/SimdAvx2.cpp PROPERTIES COMPILE_OPTIONS "/arch:AVX2;/GL-")
elseif(APPLE)
    # macOS universal (arm64 + x86_64): AVX2 solo en la porción x86_64; en arm64 el fichero compila sus funciones vacías
    set_source_files_properties(Source/SimdAvx2.cpp PROPERTIES COMPILE_OPTIONS "-Xarch_x86_64;-mavx2;-Xarch_x86_64;-mfma")
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64|i[3-6]86")
    set_source_files_properties(Source/SimdAvx2.cpp PROPERTIES COMPILE_OPTIONS "-mavx2;-mfma")
endif()

target_compile_definitions(KoniSynth PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    KONI_VERSION_LABEL="1.4.0") # versión visible (título, About, zips)
# Solo para desarrollo: el diálogo Agent (MCP) busca el puente también en Agent/KoniSynth-mcp de este repositorio. Apagado
# por defecto: una build de release no incrusta rutas del equipo que la compila
option(KONISYNTH_EMBED_REPO_PATH "Let the Agent dialog find the MCP bridge in this source tree (development builds)" OFF)
if(KONISYNTH_EMBED_REPO_PATH)
    target_compile_definitions(KoniSynth PUBLIC KONI_REPO_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
endif()

# Recursos incrustados: el icono de la aplicación para la tarjeta del diálogo About (Resources/KoniSynth-512.png, 512 × 512
# RGBA, 503 kB) y las fórmulas de Math Models del diálogo Formula... (Resources/formulas, SVG de tools/make_formula_svgs.py,
# 280 kB) y el logo del Polivoks (Resources/polivoks/logo.svg, de tools/make_polivoks_logo.py, 7 kB). Ningún sample de audio
juce_add_binary_data(KoniSynthData HEADER_NAME BinaryData.h NAMESPACE BinaryData
    SOURCES Resources/KoniSynth-512.png
            Resources/formulas/noise-burst.svg
            Resources/formulas/pick.svg
            Resources/formulas/bow.svg
            Resources/formulas/hammer.svg
            Resources/formulas/ebow.svg
            Resources/formulas/modal.svg
            Resources/formulas/buzz.svg
            Resources/formulas/reed.svg
            Resources/formulas/flute.svg
            Resources/formulas/brass.svg
            Resources/formulas/banded.svg
            Resources/formulas/shaker.svg
            Resources/formulas/mallet.svg
            Resources/formulas/stiff.svg
            Resources/polivoks/logo.svg)

target_link_libraries(KoniSynth
    PRIVATE KoniSynthData
            juce::juce_audio_utils
            juce::juce_dsp
    PUBLIC  juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)

if(APPLE)
    target_sources(KoniSynth PRIVATE Source/TouchpadReaderMac.mm) # toques del panel táctil con AppKit
    set_source_files_properties(Source/TouchpadReaderMac.mm PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
endif()

if(WIN32)
    target_link_libraries(KoniSynth PRIVATE hid) # descriptores HID de Source/TouchpadReader.cpp
endif()

# Banco de medida: carga el VST3 compilado y mide processBlock (ver Bench/KoniBench.cpp)
juce_add_console_app(KoniBench PRODUCT_NAME "KoniBench")
target_sources(KoniBench PRIVATE Bench/KoniBench.cpp Source/SimdAvx2.cpp Source/ThirdParty/MTS-ESP/libMTSClient.cpp)
target_compile_definitions(KoniBench PRIVATE
    JUCE_PLUGINHOST_VST3=1
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0)
target_link_libraries(KoniBench
    PRIVATE juce::juce_audio_processors juce::juce_audio_formats
    PUBLIC  juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)

# Pruebas del núcleo pi32v2 del futuro motor FM-1 (Bench/Fm1Tests.cpp): sin JUCE, solo Source/Fm1. Fm1Isa.cpp incluye
# la tabla de instrucciones generada (Fm1IsaTable.inc, 3,2 MB)
add_executable(KoniFm1Tests Bench/Fm1Tests.cpp Source/Fm1/Fm1Isa.cpp Source/Fm1/Fm1Cpu.cpp Source/Fm1/Fm1Fwsc.cpp
    Source/Fm1/Fm1Devices.cpp Source/Fm1/Fm1Periph.cpp Source/Fm1/Fm1Soc.cpp Source/Fm1/Fm1Hle.cpp Source/Fm1/Fm1Jit.cpp)
if(MSVC)
    target_compile_options(KoniFm1Tests PRIVATE /W4 /utf-8 /bigobj)
else()
    target_compile_options(KoniFm1Tests PRIVATE -Wall -Wextra)
endif()
# Arranca un .fwsc sin interfaz y guarda pantalla (BMP) y audio (WAV): el primer punto de validación a mano del FM-1
add_executable(KoniFm1Run Bench/Fm1Run.cpp Source/Fm1/Fm1Isa.cpp Source/Fm1/Fm1Cpu.cpp Source/Fm1/Fm1Fwsc.cpp
    Source/Fm1/Fm1Devices.cpp Source/Fm1/Fm1Periph.cpp Source/Fm1/Fm1Soc.cpp Source/Fm1/Fm1Hle.cpp Source/Fm1/Fm1Jit.cpp)
if(MSVC)
    target_compile_options(KoniFm1Run PRIVATE /W4 /utf-8 /bigobj)
    target_compile_definitions(KoniFm1Run PRIVATE _CRT_SECURE_NO_WARNINGS) # sscanf para leer las opciones
    # PDB para --hostprofile (dbghelp resuelve las muestras a función y línea); /OPT:REF,ICF conserva el binario optimizado
    target_compile_options(KoniFm1Run PRIVATE /Zi)
    target_link_options(KoniFm1Run PRIVATE /DEBUG /OPT:REF /OPT:ICF)
else()
    target_compile_options(KoniFm1Run PRIVATE -Wall -Wextra)
endif()
