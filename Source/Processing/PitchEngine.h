#pragma once
#include <juce_dsp/juce_dsp.h>

// Pitch shifting per hit using juce::dsp::PitchShift (or custom algorithm)
// For Phase 5, we'll implement a high-quality pitch shifter that works per-hit.
namespace mhat
{
    class PitchEngine
    {
    public:
        PitchEngine() = default;

        void prepare (double sampleRate, int maxBlockSize)
        {
            sr = sampleRate;
            juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) maxBlockSize, 2 };
            // We'll use a simple resampling-based pitch shift for per-hit processing
            // since JUCE's PitchShift is more for real-time streaming
        }

        void reset() noexcept
        {
            // No state to reset for per-hit processing
        }

        // Process a single hit's audio buffer with pitch shifting
        // Returns the number of output samples written
        int processHit (juce::AudioBuffer<float>& buffer, float pitchSemis, float fineCents) noexcept
        {
            if (pitchSemis == 0.0f && fineCents == 0.0f)
                return buffer.getNumSamples();

            const double totalSemitones = pitchSemis + fineCents / 100.0;
            const double ratio = std::pow (2.0, totalSemitones / 12.0);

            const int inLen = buffer.getNumSamples();
            const int outLen = (int) std::ceil (inLen / ratio);

            if (outLen <= 1 || outLen > buffer.getNumSamples() * 4)
                return inLen;

            // We need a temp buffer for the output
            juce::AudioBuffer<float> temp (buffer.getNumChannels(), outLen);

            // High-quality linear interpolation resampling
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            {
                const float* in = buffer.getReadPointer (ch);
                float* out = temp.getWritePointer (ch);

                for (int i = 0; i < outLen; ++i)
                {
                    const double srcPos = i * ratio;
                    const int idx = (int) srcPos;
                    const float frac = (float) (srcPos - idx);

                    if (idx + 1 < inLen)
                    {
                        out[i] = in[idx] + (in[idx + 1] - in[idx]) * frac;
                    }
                    else if (idx < inLen)
                    {
                        out[i] = in[idx];
                    }
                    else
                    {
                        out[i] = 0.0f;
                    }
                }
            }

            // Copy back to original buffer (resize if needed)
            if (outLen != inLen)
            {
                buffer.setSize (buffer.getNumChannels(), outLen, false, true, true);
            }

            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            {
                std::copy (temp.getReadPointer (ch),
                          temp.getReadPointer (ch) + outLen,
                          buffer.getWritePointer (ch));
            }

            return outLen;
        }

    private:
        double sr = 44100.0;
    };
}