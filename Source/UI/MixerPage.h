#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "MHatLookAndFeel.h"

// Pestana MIXER: mezcla de slots (volumen, pan, mute, solo, sends) - Fase 6
class MixerPage : public juce::Component
{
public:
    MixerPage();
    ~MixerPage() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    juce::Label label;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MixerPage)
};