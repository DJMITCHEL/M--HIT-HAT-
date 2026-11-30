#pragma once
#include <juce_dsp/juce_dsp.h>

// Per-hit compressor for Phase 5
namespace mhat
{
    class Compressor
    {
    public:
        struct Params
        {
            float thresholdDb = 0.0f;    // -60..0 dB
            float ratio = 4.0f;          // 1:1 .. inf:1
            float attackMs = 1.0f;       // 0.1..100 ms
            float releaseMs = 50.0f;     // 1..500 ms
            float kneeDb = 6.0f;         // 0..24 dB
            float makeupGainDb = 0.0f;   // -24..24 dB
            bool enabled = false;
        };

        Compressor() = default;

        void prepare (double sampleRate, int maxBlockSize)
        {
            sr = sampleRate;
            juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) maxBlockSize, 2 };
            comp.prepare (spec);
            updateParams();
        }

        void reset() noexcept
        {
            comp.reset();
        }

        void setParams (const Params& p) { params = p; updateParams(); }

        void processHit (juce::AudioBuffer<float>& buffer) noexcept
        {
            if (! params.enabled) return;

            juce::dsp::AudioBlock<float> block (buffer);
            juce::dsp::ProcessContextReplacing<float> ctx (block);
            comp.process (ctx);
        }

    private:
        void updateParams() noexcept
        {
            comp.setThreshold (params.thresholdDb);
            comp.setRatio (params.ratio);
            comp.setAttack (params.attackMs);
            comp.setRelease (params.releaseMs);
            comp.setKnee (params.kneeDb);
        }

        double sr = 44100.0;
        Params params;
        juce::dsp::Compressor<float> comp;
    };
}