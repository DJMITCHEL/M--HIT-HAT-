#pragma once
#include "PluginProcessor.h"
#include "UI/MHatLookAndFeel.h"

class MHatAudioProcessorEditor : public juce::AudioProcessorEditor,
                                 private juce::Timer
{
public:
    explicit MHatAudioProcessorEditor (MHatAudioProcessor&);
    ~MHatAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    MHatAudioProcessor& processor;
    MHatLookAndFeel laf;

    juce::TabbedComponent tabs { juce::TabbedButtonBar::TabsAtTop };
    juce::Slider masterSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> masterAttachment;

    juce::Rectangle<int> meterArea;
    float shownL = 0.0f, shownR = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MHatAudioProcessorEditor)
};
