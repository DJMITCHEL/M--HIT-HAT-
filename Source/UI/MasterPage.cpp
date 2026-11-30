#include "MasterPage.h"

MasterPage::MasterPage()
{
    label.setText ("MASTER - Fase 6-7 (pendiente)", juce::dontSendNotification);
    label.setColour (juce::Label::textColourId, juce::Colours::grey);
    label.setFont (juce::Font (juce::FontOptions (28.0f)));
    label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (label);
}

MasterPage::~MasterPage() {}

void MasterPage::paint (juce::Graphics& g)
{
    g.fillAll (mhat::bg);
}

void MasterPage::resized()
{
    label.setBounds (getLocalBounds());
}