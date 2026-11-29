#include "PluginEditor.h"

namespace
{
    const juce::Colour kYellow { 0xffffc400 };
    const juce::Colour kBlack  { 0xff0e0e0e };
    const juce::Colour kPanel  { 0xff1a1a1a };

    // Pagina provisional: se sustituye por la pestana real en fases posteriores.
    class PlaceholderPage : public juce::Component
    {
    public:
        explicit PlaceholderPage (juce::String n) : name (std::move (n)) {}

        void paint (juce::Graphics& g) override
        {
            g.fillAll (kPanel);
            g.setColour (kYellow);
            g.setFont (28.0f);
            g.drawText (name, getLocalBounds().removeFromTop (getHeight() / 2),
                        juce::Justification::centredBottom);
            g.setColour (juce::Colours::grey);
            g.setFont (14.0f);
            g.drawText ("Pendiente de implementar (fase posterior)",
                        getLocalBounds().removeFromBottom (getHeight() / 2),
                        juce::Justification::centredTop);
        }

    private:
        juce::String name;
    };
}

MHatAudioProcessorEditor::MHatAudioProcessorEditor (MHatAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setSize (1000, 640);

    const char* names[] = { "SAMPLES", "MIDI", "PITCH", "MIXER", "MASTER" };
    for (auto* n : names)
        tabs.addTab (n, kPanel, new PlaceholderPage (n), true);

    tabs.setTabBarDepth (36);
    tabs.setOutline (0);
    tabs.getTabbedButtonBar().setColour (juce::TabbedButtonBar::tabTextColourId, juce::Colours::grey);
    tabs.getTabbedButtonBar().setColour (juce::TabbedButtonBar::frontTextColourId, kYellow);
    addAndMakeVisible (tabs);

    masterSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    masterSlider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
    masterSlider.setTextValueSuffix (" dB");
    masterSlider.setColour (juce::Slider::rotarySliderFillColourId, kYellow);
    masterSlider.setColour (juce::Slider::thumbColourId, kYellow);
    addAndMakeVisible (masterSlider);
    masterAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, "master", masterSlider);
}

void MHatAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (kBlack);

    g.setColour (kYellow);
    g.setFont (36.0f);
    g.drawText ("M-HAT", 20, 8, 200, 44, juce::Justification::centredLeft);

    g.setColour (juce::Colours::grey);
    g.setFont (13.0f);
    g.drawText ("DJ MICHEL  -  HI-HAT CREATION STUDIO", 20, 48, 360, 18, juce::Justification::centredLeft);
}

void MHatAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    auto header = area.removeFromTop (74);
    masterSlider.setBounds (header.removeFromRight (110).reduced (6));
    tabs.setBounds (area);
}
