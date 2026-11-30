#pragma once
#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include "Trigger.h"
#include "Processing/EffectsEngine.h"

// Motor de audio de M-HAT.
// Fase 2: voces, MIDI con precision de muestra, master, medidores.
// Fase 3: slots dinamicos (hasta 92 = notas MIDI 36..127) con relevo SEGURO entre hilos.
// Fase 4: golpes programados por el secuenciador con volumen, pan, pitch y fine propios.
// Fase 5: procesamiento por golpe (PitchEngine, Compressor, EQ, Saturation).
//
// Relevo entre hilos (sin bloqueos en el hilo de audio):
//  - El hilo de mensajes publica ordenes (cargar sonido, previsualizar) en una cola FIFO.
//  - El hilo de audio las aplica al inicio de cada bloque.
//  - Los buffers sustituidos se devuelven por otra cola FIFO y se liberan en el hilo de mensajes.
class AudioEngine
{
public:
    static constexpr int kMaxSlots  = 92;
    static constexpr int kMaxVoices = 32;
    static constexpr int kFirstNote = 36;

    void prepare (double sampleRate, int maxBlockSize);
    void reset();

    // ---- Hilo de mensajes (cualquier hilo que NO sea el de audio) ----
    bool postSetSlot (int slot, std::shared_ptr<const juce::AudioBuffer<float>> buffer, double bufferSampleRate);
    bool postTrigger (int slot, float velocity);
    void releaseRetiredBuffers();

    // ---- Hilo de audio ----
    void setMasterGainDb (float db) noexcept;

    // 'hits' son los golpes que el secuenciador programa en este bloque (ordenados por offset).
    void processBlock (juce::AudioBuffer<float>& output, const juce::MidiBuffer& midi,
                       const mhat::ScheduledHit* hits, int numHits) noexcept;

    float takePeakL() noexcept { return peakL.exchange (0.0f); }
    float takePeakR() noexcept { return peakR.exchange (0.0f); }
    int getActiveVoiceCount() const noexcept { return activeVoices.load(); }

private:
    struct Voice
    {
        bool active = false;
        const juce::AudioBuffer<float>* buffer = nullptr;
        double position = 0.0;
        double step = 1.0;
        float gainL = 0.0f;
        float gainR = 0.0f;
        std::uint64_t startOrder = 0;

        // Fase 5: buffer procesado por golpe (para efectos por voz)
        juce::AudioBuffer<float> processedBuffer;
        int processedLen = 0;
        bool needsProcessing = false;
        mhat::EffectsEngine::Params effectsParams;
    };

    struct Slot
    {
        std::shared_ptr<const juce::AudioBuffer<float>> buffer;
        double sampleRate = 44100.0;
    };

    struct Command
    {
        enum Type { None, SetSlot, Trigger };
        Type type = None;
        int slot = 0;
        float velocity = 1.0f;
        double sampleRate = 44100.0;
        std::shared_ptr<const juce::AudioBuffer<float>> buffer;
    };

    bool postCommand (Command&& c);
    void applyCommands() noexcept;
    void handleMidi (const juce::MidiMessage& m) noexcept;
    void startVoice (const mhat::TriggerParams& p) noexcept;
    void renderVoices (float* left, float* right, int start, int num) noexcept;

    static constexpr int kQueueSize = 512;

    std::array<Slot, kMaxSlots> slots;          // propiedad exclusiva del hilo de audio
    std::array<Voice, kMaxVoices> voices;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> masterGain;
    double sampleRate = 44100.0;
    std::uint64_t orderCounter = 0;

    juce::AbstractFifo incomingFifo { kQueueSize };
    juce::AbstractFifo outgoingFifo { kQueueSize };
    std::array<Command, kQueueSize> incoming;
    std::array<std::shared_ptr<const juce::AudioBuffer<float>>, kQueueSize> outgoing;
    juce::CriticalSection producerLock;          // solo lo usan hilos que NO son de audio

    mhat::EffectsEngine effectsEngine;

    std::atomic<float> peakL { 0.0f };
    std::atomic<float> peakR { 0.0f };
    std::atomic<int> activeVoices { 0 };
};
