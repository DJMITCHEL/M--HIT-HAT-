#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Audio/AudioEngine.h"
#include "Sampler/SampleManager.h"
#include "Midi/MidiEngine.h"
#include "Midi/MidiPatternEditor.h"

class MHatAudioProcessor : public juce::AudioProcessor
{
public:
    MHatAudioProcessor();
    ~MHatAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "M-HAT"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    AudioEngine& getEngine() noexcept { return engine; }
    SampleManager& getSampleManager() noexcept { return sampleManager; }
    MidiPatternEditor& getPatternEditor() noexcept { return patternEditor; }

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    AudioEngine engine;
    SampleManager sampleManager { engine };
    mhat::MidiEngine midiEngine;
    MidiPatternEditor patternEditor { midiEngine };
    std::atomic<float>* masterParam = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MHatAudioProcessor)
};
