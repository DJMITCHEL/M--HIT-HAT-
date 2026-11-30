#include "MixerPage.h"

MixerPage::MixerPage()
{
    label.setText ("MIXER - Fase 6 (pendiente)", juce::dontSendNotification);
    label.setColour (juce::Label::textColourId, juce::Colours::grey);
    label.setFont (juce::Font (juce::FontOptions (28.0f)));
    label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (label);
}

MixerPage::~MixerPage() {}

void MixerPage::paint (juce::Graphics& g)
{
    g.fillAll (mhat::bg);
}

void MixerPage::resized()
{
    label.setBounds (getLocalBounds());
}