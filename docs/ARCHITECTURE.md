# M-HAT - Arquitectura

| Carpeta            | Clases                                                                  | Fase | Estado |
|--------------------|-------------------------------------------------------------------------|------|--------|
| Source/Audio       | AudioEngine (voces, golpes con vol/pan/pitch/fine, colas lock-free)     | 2-4  | hecho (plugin sin compilar) |
| Source/Audio       | SpscRing / Handoff (relevo seguro de datos entre hilos)                 | 4    | hecho y probado |
| Source/Sampler     | SampleManager (WAV, forma de onda, bancos, estado)                      | 3    | hecho (sin compilar) |
| Source/Midi        | Pattern, PatternOps, MidiFileIO, MidiEngine (std, SIN JUCE)             | 4    | hecho y probado (tests) |
| Source/Midi        | MidiPatternEditor (8 patrones, seleccion, estado, importar/exportar)    | 4    | hecho (sin compilar) |
| Source/Processing  | PerHitProcessor, PitchEngine, Compressor, EQ, Saturation, EffectsEngine | 5    | pendiente |
| Source/Mixer       | MixerEngine, MasterProcessor                                            | 5-6  | pendiente |
| Source/UI          | MHatLookAndFeel, SamplesPage, MidiPage; PITCH/MIXER/MASTER pendientes   | 3-7  | parcial |
| Source/Presets     | PresetManager                                                           | 8    | pendiente |
| Source/Export      | ExportManager (WAV)                                                     | 9    | pendiente |

Reglas del hilo de audio: sin asignaciones de memoria, sin bloqueos, sin disco.
Relevo: colas FIFO mensajes->audio y audio->mensajes (lo retirado se libera en el hilo de mensajes).

## Tiempo y tempo (Fase 4)
- Los patrones se guardan en musica (960 ticks por negra), no en segundos: siguen solos el BPM del DAW.
- El tempo original del MIDI importado (p. ej. 160) se guarda como dato informativo.
- Velocidad del patron: x0.5, x1, x2 (media velocidad / doble velocidad) sin tocar las notas.
- "1/2 tiempo" y "Doble tiempo" reescriben el patron (duplican o reducen su duracion).
- Reloj: transporte del host (posicion en negras + BPM) o reloj interno con boton PLAY.
- Exportar .mid: escribe el BPM actual del DAW en el archivo.

## Mapeo de notas
- Notas MIDI que entran al plugin: nota 36+N dispara el slot N+1.
- MIDI importado: modo PITCH (nota 60 = 0 st, el resto = afinacion del golpe) o modo SLOTS.
