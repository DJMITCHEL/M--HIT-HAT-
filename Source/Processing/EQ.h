#pragma once
#include <juce_dsp/juce_dsp.h>

// Per-hit EQ for Phase 5 - 3 bands: Low shelf, Mid peak, High shelf
// Using IIR filters for proper shelving EQ
namespace mhat
{
    class EQ
    {
    public:
        struct BandParams
        {
            float freq = 1000.0f;      // 20..20000 Hz
            float gainDb = 0.0f;       // -24..24 dB
            float q = 1.0f;            // 0.1..10
            bool enabled = false;
        };

        struct Params
        {
            BandParams low;   // Low shelf
            BandParams mid;   // Peak
            BandParams high;  // High shelf
        };

        EQ() = default;

        void prepare (double sampleRate, int maxBlockSize)
        {
            sr = sampleRate;
            juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) maxBlockSize, 2 };

            lowShelf.prepare (spec);
            midPeak.prepare (spec);
            highShelf.prepare (spec);

            updateParams();
        }

        void reset() noexcept
        {
            lowShelf.reset();
            midPeak.reset();
            highShelf.reset();
        }

        void setParams (const Params& p) { params = p; updateParams(); }

        void processHit (juce::AudioBuffer<float>& buffer) noexcept
        {
            if (! params.low.enabled && ! params.mid.enabled && ! params.high.enabled)
                return;

            juce::dsp::AudioBlock<float> block (buffer);
            juce::dsp::ProcessContextReplacing<float> ctx (block);

            if (params.low.enabled)  lowShelf.process (ctx);
            if (params.mid.enabled)  midPeak.process (ctx);
            if (params.high.enabled) highShelf.process (ctx);
        }

    private:
        void updateParams() noexcept
        {
            if (params.low.enabled)
            {
                *lowShelf.get<0>().state = *juce::dsp::IIR::Coefficients<float>::makeLowShelf (sr, params.low.freq, params.low.q, juce::Decibels::decibelsToGain (params.low.gainDb));
            }
            if (params.mid.enabled)
            {
                *midPeak.get<0>().state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (sr, params.mid.freq, params.mid.q, juce::Decibels::decibelsToGain (params.mid.gainDb));
            }
            if (params.high.enabled)
            {
                *highShelf.get<0>().state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf (sr, params.high.freq, params.high.q, juce::Decibels::decibelsToGain (params.high.gainDb));
            }
        }

        double sr = 44100.0;
        Params params;

        // Using ProcessorChain with IIR filters for proper shelving/peak EQ
        juce::dsp::ProcessorChain<juce::dsp::IIR::Filter<float>> lowShelf;
        juce::dsp::ProcessorChain<juce::dsp::IIR::Filter<float>> midPeak;
        juce::dsp::ProcessorChain<juce::dsp::IIR::Filter<float>> highShelf;
    };
}