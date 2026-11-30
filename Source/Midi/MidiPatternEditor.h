#pragma once
#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>
#include <array>
#include <functional>
#include <vector>
#include "MidiEngine.h"
#include "MidiFileIO.h"
#include "PatternOps.h"

// Modelo de edicion de patrones (hilo de mensajes). Guarda 8 patrones, la seleccion y el
// portapapeles, y publica cada cambio al secuenciador de audio de forma segura.
class MidiPatternEditor : public juce::ChangeBroadcaster
{
public:
    static constexpr int kNumPatterns = 8;

    explicit MidiPatternEditor (mhat::MidiEngine& engineToUse);

    // Edicion: fn se ejecuta con el patron actual y la seleccion; despues se publica al audio.
    using EditFn = std::function<void (mhat::Pattern&, std::vector<int>&)>;
    void edit (const EditFn& fn);

    mhat::Pattern getPattern() const;
    std::vector<int> getSelection() const;
    void setSelection (const std::vector<int>& ids);

    int getCurrent() const;
    void setCurrent (int index);
    bool isPatternEmpty (int index) const;
    juce::String getPatternName (int index) const;

    void duplicateCurrent();
    void combineFrom (int sourceIndex, bool append);
    void copySelection();
    void paste (int atTick);

    // Archivos MIDI
    bool importFile (const juce::File& file, const mhat::ImportOptions& options, bool append, juce::String& report);
    bool exportFile (const juce::File& file, const mhat::ExportOptions& options);
    juce::File makeTempMidi (const mhat::ExportOptions& options);

    void flushPending();   // reintenta publicar si la cola estaba llena

    juce::String getLibraryDir() const;
    void setLibraryDir (const juce::String& dir);

    mhat::MidiEngine& getEngine() noexcept { return engine; }

    juce::ValueTree toValueTree() const;
    void restore (const juce::ValueTree& tree);

private:
    void publishLocked();
    void pruneSelectionLocked();

    mhat::MidiEngine& engine;
    mutable juce::CriticalSection lock;
    std::array<mhat::Pattern, kNumPatterns> patterns;
    int current = 0;
    std::vector<int> selection;
    std::vector<mhat::Hit> clipboard;
    bool dirty = false;
    juce::String libraryDir;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MidiPatternEditor)
};
