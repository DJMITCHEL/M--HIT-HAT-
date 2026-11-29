# M-HAT - DJ MICHEL Hi-Hat Creation Studio
Plugin VST3 (JUCE + CMake) para FL Studio en Windows 64 bits.

## Estado
Fase 1: esqueleto compilable (ventana negra/amarilla, 5 pestanas vacias, parametro Master con guardado de estado, MIDI in/out declarado). No genera sonido todavia.

## Compilar en local
    cmake -B build -A x64
    cmake --build build --config Release
El VST3 queda en build/MHAT_artefacts/Release/VST3/M-HAT.vst3
Copialo a C:\Program Files\Common Files\VST3\ y reescanea plugins en FL Studio.

## Compilar con GitHub
Cada push ejecuta Actions > Build VST3. Descarga el artefacto M-HAT-VST3 al terminar.
