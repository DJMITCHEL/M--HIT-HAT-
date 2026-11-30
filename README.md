# M-HAT - DJ MICHEL Hi-Hat Creation Studio
Plugin VST3 (JUCE + CMake) para FL Studio en Windows 64 bits.

## Estado: Fase 2
- Motor de audio: 10 slots, 32 voces, disparo por MIDI (notas 36-45), master suavizado, medidores.
- Sonidos de PRUEBA sinteticos (ruido filtrado) hasta que la Fase 3 cargue tus WAV.
- Interfaz con la nueva estetica (knob de anillo luminoso, neon, medidor L/R real).
- Pendiente: sampler real, editor MIDI, efectos, presets, exportacion.

## Compilar en local
    cmake -B build -A x64
    cmake --build build --config Release
VST3: build/MHAT_artefacts/Release/VST3/M-HAT.vst3 -> copiar a C:\Program Files\Common Files\VST3\

## Compilar con GitHub
Cada push ejecuta Actions > Build VST3. Descarga el artefacto M-HAT-VST3.
