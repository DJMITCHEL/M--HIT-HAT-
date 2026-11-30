# M-HAT - DJ MICHEL Hi-Hat Creation Studio
Plugin VST3 (JUCE + CMake) para FL Studio en Windows 64 bits.

## Estado: Fase 5 (motor MIDI + procesamiento por golpe)
- Patrones: 8 patrones, golpes con volumen, pan, pitch, fine, velocity, mute y solo.
- Piano roll por slots con rejilla 1/16, 1/32, 1/64 y tresillos; velocity editable; multiseleccion.
- Importar .mid (arrastrando, boton o biblioteca de carpeta), anadir al final, combinar patrones.
- Generadores: roll (plano/crescendo/decrescendo), stutter, triplet, repetir, variacion.
- Humanizar, swing, cuantizar, copiar/pegar, 1/2 tiempo y doble tiempo.
- Tempo: sigue el BPM y la posicion del DAW; reloj interno con PLAY; velocidad x0.5 / x1 / x2.
- Exportar .mid (notas = slots o pitch) y arrastrar el patron al DAW.
- **Fase 5 - Procesamiento por golpe (pestaña PITCH):**
  - Pitch / Fine / Start / Length / Reverse por golpe
  - Compresor por golpe (threshold, ratio, attack, release, knee, makeup)
  - EQ 3 bandas por golpe (Low shelf, Mid peak, High shelf)
  - Saturacion por golpe (Soft/Hard Clip, Tube, Tape, WaveShaper)
  - FX bypass global por golpe
- **UI redimensionable:** arrastra las esquinas de la ventana para cambiar el tamaño.
- Tests del nucleo sin JUCE: `cmake -S . -B build-tests -DMHAT_ONLY_TESTS=ON && cmake --build build-tests && ctest --test-dir build-tests`

## Compilar en local
    cmake -B build -A x64
    cmake --build build --config Release
VST3: build/MHAT_artefacts/Release/VST3/M-HAT.vst3 -> copiar a C:\Program Files\Common Files\VST3\

## Compilar con GitHub
Cada push ejecuta los tests del nucleo y compila el VST3 (Actions > M-HAT-VST3).

## Tus MIDIs
No subas MIDIs de terceros a un repositorio publico. Usa "Carpeta de MIDIs..." dentro del plugin para apuntar a ellos.
