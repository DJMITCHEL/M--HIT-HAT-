#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <memory>
#include "../Midi/MidiPatternEditor.h"
#include "../Sampler/SampleManager.h"
#include "MHatLookAndFeel.h"

class PianoRoll;
class DragHandle;
class LibraryModel;

// Pestana MIDI: piano roll por slots, velocity, parametros por golpe, generadores
// (roll, stutter, triplet, repetir, variacion), humanizar, swing, tempo, biblioteca,
// importar / exportar .mid y arrastrar el patron al DAW.
class MidiPage : public juce::Component,
                 public juce::FileDragAndDropTarget,
                 private juce::ChangeListener,
                 private juce::Timer
{
public:
    MidiPage (MidiPatternEditor& editor, SampleManager& samples);
    ~MidiPage() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int, int) override;

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void timerCallback() override;

    void syncUi();
    void applyParam (const std::function<void (mhat::Hit&)>& fn);
    void rescanLibrary();
    void importPath (const juce::File& f, bool append);
    mhat::ImportOptions currentImportOptions() const;
    mhat::ExportOptions currentExportOptions() const;
    int gridTicks() const;
    void say (const juce::String& s);

    MidiPatternEditor& editor;
    SampleManager& samples;

    std::unique_ptr<PianoRoll> roll;
    std::unique_ptr<DragHandle> dragHandle;
    std::unique_ptr<LibraryModel> libModel;
    std::unique_ptr<juce::ListBox> library;
    juce::Viewport viewport;

    std::array<juce::TextButton, MidiPatternEditor::kNumPatterns> patternButtons;
    juce::TextButton dupButton { "Duplicar" }, combineButton { "Combinar..." },
                     importButton { "Importar MID..." }, appendButton { "Anadir MID..." },
                     exportButton { "Exportar .mid..." };

    juce::TextButton playButton { "PLAY" }, syncButton { "Tempo del DAW" },
                     speedHalf { "x0.5" }, speedOne { "x1" }, speedDouble { "x2" };
    juce::Slider bpmSlider;
    juce::Label bpmLabel { {}, "BPM" }, gridLabel { {}, "Rejilla" };
    juce::ComboBox gridBox, shapeBox, expNotesBox, expLoopsBox, importModeBox, importSlotBox;

    juce::TextButton rollButton { "Roll" }, stutterButton { "Stutter" }, tripletButton { "Triplet" },
                     repeatButton { "Repetir" }, variationButton { "Variacion" }, humanizeButton { "Humanizar" },
                     quantizeButton { "Cuantizar" }, swingButton { "Swing" }, halfButton { "1/2 tiempo" },
                     doubleButton { "Doble tiempo" }, copyButton { "Copiar" }, pasteButton { "Pegar" },
                     deleteButton { "Borrar" }, allButton { "Todo" }, libFolderButton { "Carpeta de MIDIs..." };
    juce::Slider swingSlider;

    struct ParamRow { juce::Label label; juce::Slider slider; };
    std::array<ParamRow, 7> params;
    juce::TextButton reverseButton { "Reverse (fase 5)" }, muteButton { "Mute" }, soloButton { "Solo" },
                     fxButton { "FX bypass (fase 5)" };
    juce::Label statusLabel;

    bool updatingUi = false;
    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MidiPage)
};
