# M-HAT - Arquitectura

| Carpeta            | Clases                                                                  | Fase | Estado |
|--------------------|-------------------------------------------------------------------------|------|--------|
| Source/Audio       | AudioEngine (voces, golpes con vol/pan/pitch/fine, colas lock-free)     | 2-5  | hecho |
| Source/Audio       | SpscRing / Handoff (relevo seguro de datos entre hilos)                 | 4    | hecho y probado |
| Source/Sampler     | SampleManager (WAV, forma de onda, bancos, estado)                      | 3    | hecho |
| Source/Midi        | Pattern, PatternOps, MidiFileIO, MidiEngine (std, SIN JUCE)             | 4    | hecho y probado (tests) |
| Source/Midi        | MidiPatternEditor (8 patrones, seleccion, estado, importar/exportar)    | 4    | hecho |
| Source/Processing  | PitchEngine, Compressor, EQ, Saturation, EffectsEngine                  | 5    | hecho |
| Source/Mixer       | MixerEngine, MasterProcessor                                            | 6    | pendiente |
| Source/UI          | MHatLookAndFeel, SamplesPage, MidiPage, PitchPage, MixerPage, MasterPage| 3-7  | parcial |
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

## Fase 5: Procesamiento por golpe (PITCH)
Cada golpe tiene sus propios parametros de procesamiento:
- **Pitch/Fine**: -24..+24 semitonos, -100..+100 cents (resampling de alta calidad)
- **Start/Length**: recorte de inicio (0..100%) y duracion (1..200%)
- **Reverse**: inversion del sample
- **Compresor**: threshold (-60..0 dB), ratio (1:1..20:1), attack/release, knee, makeup gain
- **EQ 3 bandas**: Low shelf, Mid peak, High shelf con freq/gain/Q
- **Saturacion**: Soft/Hard Clip, Tube, Tape, WaveShaper con drive/mix/output
- **FX Bypass**: bypass global por golpe
