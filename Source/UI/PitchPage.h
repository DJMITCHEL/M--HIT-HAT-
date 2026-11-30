#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "MHatLookAndFeel.h"
#include "../Midi/MidiPatternEditor.h"
#include "../Audio/Trigger.h"

// Pestana PITCH: control de pitch/fine/start/length/reverse por golpe + efectos
class PitchPage : public juce::Component,
                  private juce::ChangeListener,
                  private juce::Timer
{
public:
    PitchPage (MidiPatternEditor& editor);
    ~PitchPage() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void timerCallback() override;

    void syncUi();
    void applyPitchParam (const std::function<void (mhat::Hit&)>& fn);

    MidiPatternEditor& editor;

    struct ParamRow
    {
        juce::Label label;
        juce::Slider slider;
    };

    // Pitch/Fine/Start/Length/Reverse
    std::array<ParamRow, 5> pitchParams;
    juce::TextButton reverseButton { "Reverse" };

    // Compressor
    juce::Label compLabel { {}, "COMPRESOR" };
    struct CompRow { juce::Label label; juce::Slider slider; };
    std::array<CompRow, 6> compParams;
    juce::TextButton compEnableButton { "ON" };

    // EQ
    juce::Label eqLabel { {}, "EQ 3 BANDAS" };
    struct EqRow { juce::Label label; juce::Slider freqSlider; juce::Slider gainSlider; juce::Slider qSlider; juce::TextButton enableButton; };
    std::array<EqRow, 3> eqParams;
    const char* eqNames[3] = { "LOW", "MID", "HIGH" };

    // Saturation
    juce::Label satLabel { {}, "SATURACION" };
    struct SatRow { juce::Label label; juce::Slider slider; };
    std::array<SatRow, 3> satParams;
    juce::ComboBox satTypeBox;
    juce::TextButton satEnableButton { "ON" };

    juce::Label statusLabel;
    bool updatingUi = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PitchPage)
};