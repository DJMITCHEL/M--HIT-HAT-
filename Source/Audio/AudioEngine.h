#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>
#include <cstdint>
#include <memory>

// Motor de audio de M-HAT (Fase 2).
// - 10 slots de sonido, notas MIDI 36..45 -> slots 1..10.
// - 32 voces polifonicas, disparo con precision de muestra.
// - Interpolacion lineal y conversion de frecuencia de muestreo.
// - Ganancia master suavizada y medidores de pico.
// El hilo de audio no reserva memoria, no usa bloqueos ni accede a disco.
class AudioEngine
{
public:
    static constexpr int kNumSlots  = 10;
    static constexpr int kMaxVoices = 32;
    static constexpr int kFirstNote = 36;

    void prepare (double sampleRate, int maxBlockSize);
    void reset();

    // NO apto para el hilo de audio: solo llamar con el audio parado (prepareToPlay).
    // La Fase 3 lo sustituye por un relevo seguro entre hilos.
    void setSlotBuffer (int slot, std::shared_ptr<const juce::AudioBuffer<float>> buffer, double bufferSampleRate);

    // SONIDOS DE PRUEBA SINTETICOS (ruido filtrado). Solo para verificar el motor.
    // No son tus sonidos: la Fase 3 los reemplaza por tus WAV.
    void loadTestSamples();

    void setMasterGainDb (float db) noexcept;
    void processBlock (juce::AudioBuffer<float>& output, const juce::MidiBuffer& midi) noexcept;

    float takePeakL() noexcept { return peakL.exchange (0.0f); }
    float takePeakR() noexcept { return peakR.exchange (0.0f); }
    int getActiveVoiceCount() const noexcept { return activeVoices.load(); }

private:
    struct Voice
    {
        bool active = false;
        int note = -1;
        const juce::AudioBuffer<float>* buffer = nullptr;
        double position = 0.0;
        double step = 1.0;
        float gain = 0.0f;
        std::uint64_t startOrder = 0;
    };

    struct Slot
    {
        std::shared_ptr<const juce::AudioBuffer<float>> buffer;
        double sampleRate = 44100.0;
    };

    void handleMidi (const juce::MidiMessage& m) noexcept;
    void startVoice (int note, float velocity) noexcept;
    void renderVoices (float* left, float* right, int start, int num) noexcept;

    std::array<Slot, kNumSlots> slots;
    std::array<Voice, kMaxVoices> voices;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> masterGain;
    double sampleRate = 44100.0;
    std::uint64_t orderCounter = 0;

    std::atomic<float> peakL { 0.0f };
    std::atomic<float> peakR { 0.0f };
    std::atomic<int> activeVoices { 0 };
};
