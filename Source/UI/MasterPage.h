#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "MHatLookAndFeel.h"

// Pestana MASTER: master output (limiter, metering, export) - Fase 6-7
class MasterPage : public juce::Component
{
public:
    MasterPage();
    ~MasterPage() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    juce::Label label;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MasterPage)
};