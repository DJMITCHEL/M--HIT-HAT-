# M-HAT - DJ MICHEL Hi-Hat Creation Studio
Plugin VST3 (JUCE + CMake) para FL Studio en Windows 64 bits.

## Estado: Fase 3 (sampler)
- Pestana SAMPLES: 10 slots iniciales ampliables hasta 92, cargar WAV (uno o varios), arrastrar y soltar,
  forma de onda real, nombre / duracion / frecuencia de muestreo, preescucha, vaciar slot.
- Bancos (.mhatbank): guardar y cargar. Las rutas se guardan absolutas y relativas al banco.
- Los sonidos cargados se guardan con el proyecto del DAW.
- Boton "Sonidos de prueba (TEST)": ruido sintetico para probar el motor. NO son sonidos reales.
- Pendiente: editor MIDI, efectos por golpe, compresor, presets, exportacion.

## Compilar en local
    cmake -B build -A x64
    cmake --build build --config Release
VST3: build/MHAT_artefacts/Release/VST3/M-HAT.vst3 -> copiar a C:\Program Files\Common Files\VST3\

## Compilar con GitHub
Cada push ejecuta Actions > Build VST3. Descarga el artefacto M-HAT-VST3.
