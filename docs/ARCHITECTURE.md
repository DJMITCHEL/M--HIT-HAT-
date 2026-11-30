# M-HAT - Arquitectura

| Carpeta            | Clases                                                                  | Fase | Estado |
|--------------------|-------------------------------------------------------------------------|------|--------|
| Source/Audio       | AudioEngine (voces, MIDI sample-accurate, master, medidores)            | 2    | hecho (sin compilar/probar) |
| Source/Audio       | VoiceManager (se separara del motor cuando haya efectos por golpe)      | 5    | pendiente |
| Source/Sampler     | SampleManager (cargar WAV, bancos, relevo seguro entre hilos)           | 3    | pendiente |
| Source/Midi        | MidiEngine, MidiPatternEditor                                           | 4    | pendiente |
| Source/Processing  | PerHitProcessor, PitchEngine, Compressor, EQ, Saturation, EffectsEngine | 5    | pendiente |
| Source/Mixer       | MixerEngine, MasterProcessor                                            | 5-6  | pendiente |
| Source/UI          | MHatLookAndFeel (hecho), pestanas SAMPLES/MIDI/PITCH/MIXER/MASTER       | 7    | parcial |
| Source/Presets     | PresetManager                                                           | 8    | pendiente |
| Source/Export      | ExportManager                                                           | 9    | pendiente |

Reglas del hilo de audio: sin asignaciones de memoria, sin bloqueos, sin disco.
Mapeo provisional: notas MIDI 36..45 -> slots 1..10.
