#pragma once
#include <juce_dsp/juce_dsp.h>
#include "PitchEngine.h"
#include "Compressor.h"
#include "EQ.h"
#include "Saturation.h"

// EffectsEngine combines all per-hit processing for Phase 5
namespace mhat
{
    class EffectsEngine
    {
    public:
        struct Params
        {
            // Pitch
            float pitchSemis = 0.0f;
            float fineCents = 0.0f;

            // Start/Length/Reverse (sample-level)
            float startPct = 0.0f;      // 0..1
            float lengthPct = 100.0f;   // 1..200%
            bool reverse = false;

            // Compressor
            Compressor::Params compressor;

            // EQ
            EQ::Params eq;

            // Saturation
            Saturation::Params saturation;

            // FX bypass
            bool fxBypass = false;
        };

        EffectsEngine() = default;

        void prepare (double sampleRate, int maxBlockSize)
        {
            sr = sampleRate;
            pitch.prepare (sampleRate, maxBlockSize);
            comp.prepare (sampleRate, maxBlockSize);
            eq.prepare (sampleRate, maxBlockSize);
            sat.prepare (sampleRate, maxBlockSize);
        }

        void reset() noexcept
        {
            pitch.reset();
            comp.reset();
            eq.reset();
            sat.reset();
        }

        void setParams (const Params& p) { params = p; }

        // Process a single hit's audio buffer through the entire effects chain
        // Input: buffer with the raw sample for this hit
        // Output: buffer with processed audio (may have different length due to pitch/start/length/reverse)
        void processHit (juce::AudioBuffer<float>& buffer) noexcept
        {
            if (params.fxBypass) return;

            // 1. Apply start offset (trim beginning)
            if (params.startPct > 0.0f)
            {
                const int startSample = (int) (buffer.getNumSamples() * params.startPct / 100.0f);
                if (startSample > 0 && startSample < buffer.getNumSamples())
                {
                    juce::AudioBuffer<float> temp (buffer.getNumChannels(), buffer.getNumSamples() - startSample);
                    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                    {
                        std::copy (buffer.getReadPointer (ch) + startSample,
                                  buffer.getReadPointer (ch) + buffer.getNumSamples(),
                                  temp.getWritePointer (ch));
                    }
                    buffer.setSize (buffer.getNumChannels(), temp.getNumSamples(), false, true, true);
                    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                        std::copy (temp.getReadPointer (ch), temp.getReadPointer (ch) + temp.getNumSamples(),
                                  buffer.getWritePointer (ch));
                }
            }

            // 2. Apply reverse
            if (params.reverse)
            {
                for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                {
                    std::reverse (buffer.getWritePointer (ch), buffer.getWritePointer (ch) + buffer.getNumSamples());
                }
            }

            // 3. Apply pitch shifting
            pitch.processHit (buffer, params.pitchSemis, params.fineCents);

            // 4. Apply length scaling (after pitch, so it affects the pitched audio)
            if (params.lengthPct != 100.0f)
            {
                const float lengthRatio = params.lengthPct / 100.0f;
                const int newLen = (int) std::ceil (buffer.getNumSamples() * lengthRatio);

                if (newLen > 1 && newLen != buffer.getNumSamples())
                {
                    juce::AudioBuffer<float> temp (buffer.getNumChannels(), newLen);
                    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                    {
                        const float* in = buffer.getReadPointer (ch);
                        float* out = temp.getWritePointer (ch);
                        const double ratio = (double) buffer.getNumSamples() / (double) newLen;

                        for (int i = 0; i < newLen; ++i)
                        {
                            const double srcPos = i * ratio;
                            const int idx = (int) srcPos;
                            const float frac = (float) (srcPos - idx);

                            if (idx + 1 < buffer.getNumSamples())
                            {
                                out[i] = in[idx] + (in[idx + 1] - in[idx]) * frac;
                            }
                            else if (idx < buffer.getNumSamples())
                            {
                                out[i] = in[idx];
                            }
                            else
                            {
                                out[i] = 0.0f;
                            }
                        }
                    }

                    buffer.setSize (buffer.getNumChannels(), newLen, false, true, true);
                    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                        std::copy (temp.getReadPointer (ch), temp.getReadPointer (ch) + newLen,
                                  buffer.getWritePointer (ch));
                }
            }

            // 5. Compressor
            comp.setParams (params.compressor);
            comp.processHit (buffer);

            // 6. EQ
            eq.setParams (params.eq);
            eq.processHit (buffer);

            // 7. Saturation
            sat.setParams (params.saturation);
            sat.processHit (buffer);
        }

    private:
        double sr = 44100.0;
        Params params;
        PitchEngine pitch;
        Compressor comp;
        EQ eq;
        Saturation sat;
    };
}