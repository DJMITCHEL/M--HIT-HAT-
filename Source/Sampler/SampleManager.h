#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>
#include <memory>
#include <vector>
#include "../Audio/AudioEngine.h"

// Gestor de muestras (hilo de mensajes). Lee los archivos de audio, calcula la forma de onda
// real y entrega los sonidos al motor de audio de forma segura.
// Empieza con 10 slots y crece hasta AudioEngine::kMaxSlots (92 = notas MIDI 36..127).
class SampleManager : public juce::ChangeBroadcaster
{
public:
    static constexpr int kInitialSlots = 10;

    struct Entry
    {
        juce::String name;
        juce::File file;
        double durationSec = 0.0;
        double sampleRate = 0.0;
        int numChannels = 0;
        bool isTest = false;      // sonido sintetico de prueba (NO es del usuario)
        bool missing = false;     // archivo no encontrado al restaurar
        std::shared_ptr<const juce::AudioBuffer<float>> buffer;
        std::shared_ptr<const std::vector<float>> peaks;   // forma de onda real (maximos por tramo)

        bool isLoaded() const noexcept { return buffer != nullptr; }
    };

    explicit SampleManager (AudioEngine& engineToUse);

    int getNumSlots() const;
    Entry getEntry (int slot) const;
    bool addSlot();

    bool loadFile (int slot, const juce::File& file, juce::String* error = nullptr);
    int loadFiles (int startSlot, const juce::StringArray& paths, juce::String& report);
    void clearSlot (int slot);
    void clearAll();
    void preview (int slot);
    void loadTestSounds();   // rellena SOLO los slots vacios de los 10 primeros

    // Bancos (.mhatbank, XML)
    bool saveBank (const juce::File& file);
    bool loadBank (const juce::File& file, juce::String& report);

    // Estado del plugin (proyecto del DAW)
    juce::ValueTree toValueTree (const juce::File& relativeTo = juce::File()) const;
    void restoreFromValueTree (const juce::ValueTree& tree, const juce::File& baseDir = juce::File());

private:
    bool decode (const juce::File& file, Entry& out, juce::String& error);
    void setEntry (int slot, Entry e);
    static Entry makeTestEntry (int slot);

    AudioEngine& engine;
    juce::AudioFormatManager formatManager;
    mutable juce::CriticalSection lock;
    std::vector<Entry> entries;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SampleManager)
};
