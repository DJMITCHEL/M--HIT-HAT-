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
}

bool MHatAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void MHatAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    engine.setMasterGainDb (masterParam->load());

    // Transporte del host (FL Studio): reproduccion, posicion en negras y BPM.
    mhat::TransportInfo ti;
    if (auto* ph = getPlayHead())
    {
        const auto pos = ph->getPosition();
        if (pos.hasValue())
        {
            ti.playing = pos->getIsPlaying();

            const auto ppq = pos->getPpqPosition();
            if (ppq.hasValue()) { ti.hasPpq = true; ti.ppq = *ppq; }

            const auto bpm = pos->getBpm();
            if (bpm.hasValue()) { ti.hasBpm = true; ti.bpm = *bpm; }
        }
    }

    const int numHits = midiEngine.process (ti, buffer.getNumSamples(), getSampleRate());
    engine.processBlock (buffer, midiMessages, midiEngine.scheduled(), numHits);
}

juce::AudioProcessorEditor* MHatAudioProcessor::createEditor()
{
    return new MHatAudioProcessorEditor (*this);
}

void MHatAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.removeChild (state.getChildWithName ("SAMPLES"), nullptr);
    state.removeChild (state.getChildWithName ("PATTERNS"), nullptr);
    state.appendChild (sampleManager.toValueTree(), nullptr);
    state.appendChild (patternEditor.toValueTree(), nullptr);
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void MHatAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        apvts.replaceState (tree);
        sampleManager.restoreFromValueTree (tree.getChildWithName ("SAMPLES"));
        patternEditor.restore (tree.getChildWithName ("PATTERNS"));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MHatAudioProcessor();
}
