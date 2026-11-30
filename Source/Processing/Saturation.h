#pragma once
#include <juce_dsp/juce_dsp.h>
#include <cmath>

// Per-hit saturation/distortion for Phase 5
namespace mhat
{
    class Saturation
    {
    public:
        enum class Type
        {
            SoftClip,
            HardClip,
            Tube,
            Tape,
            WaveShaper
        };

        struct Params
        {
            Type type = Type::SoftClip;
            float drive = 1.0f;         // 1..20
            float mix = 1.0f;           // 0..1 (dry/wet)
            float outputGainDb = 0.0f;  // -24..24 dB
            bool enabled = false;
        };

        Saturation() = default;

        void prepare (double sampleRate, int maxBlockSize)
        {
            sr = sampleRate;
        }

        void reset() noexcept {}

        void setParams (const Params& p) { params = p; }

        void processHit (juce::AudioBuffer<float>& buffer) noexcept
        {
            if (! params.enabled || params.drive <= 1.0f) return;

            const float drive = params.drive;
            const float mix = juce::jlimit (0.0f, 1.0f, params.mix);
            const float outGain = juce::Decibels::decibelsToGain (params.outputGainDb);

            const int numChannels = buffer.getNumChannels();
            const int numSamples = buffer.getNumSamples();

            for (int ch = 0; ch < numChannels; ++ch)
            {
                float* data = buffer.getWritePointer (ch);
                for (int i = 0; i < numSamples; ++i)
                {
                    float x = data[i] * drive;
                    float y = 0.0f;

                    switch (params.type)
                    {
                        case Type::SoftClip:
                            y = std::tanh (x);
                            break;

                        case Type::HardClip:
                            y = juce::jlimit (-1.0f, 1.0f, x);
                            break;

                        case Type::Tube:
                            // Asymmetric tube-like saturation
                            y = (std::exp (x) - std::exp (-x)) / (std::exp (x) + std::exp (-x));
                            break;

                        case Type::Tape:
                            // Tape-like saturation with soft knee compression
                            y = std::tanh (x * 1.5f) * 0.8f + std::tanh (x * 0.5f) * 0.2f;
                            break;

                        case Type::WaveShaper:
                            // Polynomial waveshaper: x - x^3/3
                            y = x - x * x * x / 3.0f;
                            y = juce::jlimit (-1.0f, 1.0f, y);
                            break;
                    }

                    // Dry/wet mix
                    data[i] = data[i] * (1.0f - mix) + y * outGain * mix;
                }
            }
        }

    private:
        double sr = 44100.0;
        Params params;
    };
}