# M-HAT - Arquitectura (Fase 1)

| Carpeta            | Clases previstas                                                        | Fase |
|--------------------|-------------------------------------------------------------------------|------|
| Source/Audio       | AudioEngine, VoiceManager                                               | 2    |
| Source/Sampler     | SampleManager                                                           | 3    |
| Source/Midi        | MidiEngine, MidiPatternEditor                                           | 4    |
| Source/Processing  | PerHitProcessor, PitchEngine, Compressor, EQProcessor, SaturationProcessor, EffectsEngine | 5 |
| Source/Mixer       | MixerEngine, MasterProcessor                                            | 5-6  |
| Source/UI          | Pestanas SAMPLES, MIDI, PITCH, MIXER, MASTER                            | 7    |
| Source/Presets     | PresetManager                                                           | 8    |
| Source/Export      | ExportManager                                                           | 9    |

Reglas del hilo de audio: sin asignaciones de memoria, sin bloqueos, sin disco.
Estado del plugin: AudioProcessorValueTreeState + XML (ya funciona con el parametro "master").
