#include "PluginProcessor.h"
#include "PluginEditor.h"

MHatAudioProcessor::MHatAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    masterParam = apvts.getRawParameterValue ("master");
}

juce::AudioProcessorValueTreeState::ParameterLayout MHatAudioProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "master", 1 }, "Master",
        juce::NormalisableRange<float> (-60.0f, 6.0f, 0.1f), 0.0f));
    return layout;
}

void MHatAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    engine.loadTestSamples(); // FASE 2: sonidos sinteticos de prueba (Fase 3 -> tus WAV)
}

bool MHatAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void MHatAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    engine.setMasterGainDb (masterParam->load());
    engine.processBlock (buffer, midiMessages);
}

juce::AudioProcessorEditor* MHatAudioProcessor::createEditor()
{
    return new MHatAudioProcessorEditor (*this);
}

void MHatAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void MHatAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MHatAudioProcessor();
}
