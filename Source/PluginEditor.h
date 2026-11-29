#pragma once
#include "PluginProcessor.h"

class MHatAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit MHatAudioProcessorEditor (MHatAudioProcessor&);
    ~MHatAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    MHatAudioProcessor& processor;

    juce::TabbedComponent tabs { juce::TabbedButtonBar::TabsAtTop };
    juce::Slider masterSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> masterAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MHatAudioProcessorEditor)
};
