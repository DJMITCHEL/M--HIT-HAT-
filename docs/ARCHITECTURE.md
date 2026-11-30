# M-HAT - Arquitectura

| Carpeta            | Clases                                                                  | Fase | Estado |
|--------------------|-------------------------------------------------------------------------|------|--------|
| Source/Audio       | AudioEngine (voces, MIDI, master, medidores, colas lock-free)           | 2-3  | hecho (sin compilar/probar) |
| Source/Audio       | VoiceManager (se separara cuando haya efectos por golpe)                | 5    | pendiente |
| Source/Sampler     | SampleManager (WAV, forma de onda, bancos, estado, relevo seguro)       | 3    | hecho (sin compilar/probar) |
| Source/Midi        | MidiEngine, MidiPatternEditor                                           | 4    | pendiente |
| Source/Processing  | PerHitProcessor, PitchEngine, Compressor, EQ, Saturation, EffectsEngine | 5    | pendiente |
| Source/Mixer       | MixerEngine, MasterProcessor                                            | 5-6  | pendiente |
| Source/UI          | MHatLookAndFeel, SamplesPage (hecho); MIDI/PITCH/MIXER/MASTER           | 7    | parcial |
| Source/Presets     | PresetManager                                                           | 8    | pendiente |
| Source/Export      | ExportManager                                                           | 9    | pendiente |

Reglas del hilo de audio: sin asignaciones de memoria, sin bloqueos, sin disco.
Relevo de muestras: cola FIFO mensajes->audio (ordenes) y audio->mensajes (buffers retirados,
se liberan en el hilo de mensajes). Los slots pertenecen en exclusiva al hilo de audio.
Mapeo: slot N = nota MIDI 36+N (maximo 92 slots, notas 36..127).
